#!/usr/bin/python
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Independent re-implementation of TVM ``node.SaveJSON`` for AscendC.

This module mirrors ``src/node/serialization.cc`` (``SaveJSON``) and produces the
same ``{root, nodes, b64ndarrays, attrs}`` JSON graph. It does not import
``tbe`` or ``tvm`` so it can run without TBE-TIK installed.

The input is an independent representation built by the AscendC producer:
lists/tuples become ``Array`` nodes, dicts become ``Map`` nodes, and node
objects expose ``_type_key`` plus either ``_visit_attrs()`` or an ``attrs``
dict. ``attrs`` must be provided in the same order as the TVM ``VisitAttrs``
declaration so that node indices match the legacy output.

Container elements must already be graph references (nodes, arrays, maps); raw
scalars are rejected. This matches TVM, whose ``Array``/``Map`` hold
``ObjectRef`` only. Use ``int_imm``/``string`` to wrap scalar values.
"""

import base64
import json

TVM_JSON_API_VERSION = "1.0"
TVM_VERSION = "0.8.0"


class TVMJsonError(TypeError):
    """Raise when the input cannot be serialized to a TVM JSON graph"""


def _to_repr_bytes(value):
    if isinstance(value, str):
        return value.encode("utf-8")
    if isinstance(value, (bytes, bytearray)):
        return bytes(value)
    raise TVMJsonError("repr_bytes must be str, bytes or bytearray, got %s" % type(value).__name__)


def _to_ndarray_bytes(value):
    if isinstance(value, (bytes, bytearray)):
        return bytes(value)
    raise TVMJsonError("NDArray serialized payload must be bytes or bytearray, got %s" % type(value).__name__)


class Node:
    """A graph node with ordered attributes or a byte representation."""

    def __init__(self, type_key, attrs=None, repr_bytes=None):
        self._type_key = type_key
        self.attrs = {} if attrs is None else dict(attrs)
        self.repr_bytes = None if repr_bytes is None else _to_repr_bytes(repr_bytes)


class String(Node):
    """A ``runtime.String`` node (so it is serialized via repr)."""

    def __init__(self, value):
        super().__init__("runtime.String", repr_bytes=value)


class NDArray:
    """A tensor payload, not a graph node.

    This deliberately does not inherit :class:`node`: it is never emitted into
    ``nodes``. A node references it from an attribute, and it is written to the
    top-level ``b64ndarrays`` list. ``serialized`` must be ``bytes`` or
    ``bytearray`` holding the raw payload already encoded by the dmlc stream;
    unlike ``repr_bytes`` it never accepts ``str``.
    """

    def __init__(self, serialized):
        self.serialized = _to_ndarray_bytes(serialized)


def node(type_key, **attrs):
    return Node(type_key, attrs)


def string(value):
    return String(value)


def int_imm(value, dtype="int32"):
    return Node("IntImm", {"dtype": dtype, "value": int(value), "span": None})


def _shape_dims(shape, shared_shape=None):
    if isinstance(shared_shape, (list, tuple)):
        if shape is shared_shape:
            return shared_shape
        shape = tuple(shape)
        if len(shape) == len(shared_shape) and all(
            _same_shape_dim(item, dim) for item, dim in zip(shape, shared_shape)
        ):
            return shared_shape
    return [item if _is_graph_ref(item) else int_imm(item) for item in shape]


def _same_shape_dim(item, dim):
    if _is_graph_ref(item):
        return item is dim
    return (
        isinstance(dim, Node)
        and dim._type_key == "IntImm"
        and dim.repr_bytes is None
        and dim.attrs == {"dtype": "int32", "value": int(item), "span": None}
    )


def tensor(dtype, shape, op, value_index=0):
    op_shape = None
    if isinstance(op, Node) and op._type_key == "PlaceholderOp":
        # TVM's placeholder tensor and operation share a single Array node.
        op_shape = op.attrs.get("shape")
    return Node(
        "Tensor", {"shape": _shape_dims(shape, op_shape), "dtype": dtype, "op": op, "value_index": int(value_index)}
    )


def placeholder_op(name, shape, dtype, tag="", attrs=None):
    return Node(
        "PlaceholderOp",
        {
            "name": name,
            "tag": tag,
            "attrs": dict(attrs) if attrs is not None else {},
            "shape": _shape_dims(shape),
            "dtype": dtype,
        },
    )


def _is_graph_ref(value):
    return isinstance(value, (list, tuple, dict)) or hasattr(value, "_type_key")


def _is_printable(data):
    return all(0x20 <= byte < 0x7F for byte in data)


def _node_attrs(obj):
    visitor = getattr(obj, "_visit_attrs", None)
    if callable(visitor):
        return list(visitor())
    attrs = getattr(obj, "attrs", None)
    if isinstance(attrs, dict):
        return list(attrs.items())
    return []


class _Indexer:
    """Port of ``NodeIndexer``: DFS index with dedup and a null node at 0."""

    def __init__(self):
        self._node_index = {}
        self.nodes = [None]
        self.node_attrs = {}
        self._tensor_index = {}
        self.tensors = []

    def make_index(self, obj):
        if obj is None:
            return
        if isinstance(obj, NDArray):
            self._index_tensor(obj)
            return
        if not _is_graph_ref(obj):
            return
        key = id(obj)
        if key in self._node_index:
            return
        self._node_index[key] = len(self.nodes)
        self.nodes.append(obj)
        if isinstance(obj, (list, tuple)):
            for item in obj:
                self.make_index(item)
        elif isinstance(obj, dict):
            all_str = all(isinstance(k, str) for k in obj)
            for k, v in obj.items():
                if not all_str:
                    self.make_index(k)
                self.make_index(v)
        elif getattr(obj, "repr_bytes", None) is not None:
            return
        else:
            attrs = _node_attrs(obj)
            self.node_attrs[key] = attrs
            for _, value in attrs:
                self.make_index(value)

    def _index_tensor(self, obj):
        key = id(obj)
        if key not in self._tensor_index:
            self._tensor_index[key] = len(self.tensors)
            self.tensors.append(obj)

    def index_of(self, obj):
        if obj is None:
            return 0
        index = self._node_index.get(id(obj))
        if index is None:
            raise TVMJsonError("object was not indexed before serialization: %r" % (type(obj),))
        return index

    def tensor_index_of(self, obj):
        index = self._tensor_index.get(id(obj))
        if index is None:
            raise TVMJsonError("ndarray was not indexed before serialization")
        return index


def _attr_str(value, indexer):
    if value is None:
        return "0"
    if isinstance(value, NDArray):
        return str(indexer.tensor_index_of(value))
    if _is_graph_ref(value):
        return str(indexer.index_of(value))
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, float):
        return format(value, ".17g")
    if isinstance(value, str):
        return value
    raise TVMJsonError("unsupported attribute type: %s" % type(value).__name__)


def _build_node(obj, indexer):
    if obj is None:
        return {"type_key": ""}
    if isinstance(obj, (list, tuple)):
        out = {"type_key": "Array"}
        data = [indexer.index_of(item) for item in obj]
        if data:
            out["data"] = data
        return out
    if isinstance(obj, dict):
        all_str = all(isinstance(k, str) for k in obj)
        out = {"type_key": "Map"}
        if all_str:
            keys = list(obj.keys())
            data = [indexer.index_of(obj[k]) for k in keys]
            if keys:
                out["keys"] = keys
            if data:
                out["data"] = data
        else:
            data = []
            for k, v in obj.items():
                data.append(indexer.index_of(k))
                data.append(indexer.index_of(v))
            if data:
                out["data"] = data
        return out

    repr_bytes = getattr(obj, "repr_bytes", None)
    out = {"type_key": obj._type_key}
    if repr_bytes is not None:
        if not repr_bytes:
            return out
        if _is_printable(repr_bytes):
            out["repr_str"] = repr_bytes.decode("ascii")
        else:
            # The TVM stream writes a little-endian uint64 length before the bytes.
            payload = len(repr_bytes).to_bytes(8, "little") + repr_bytes
            out["repr_b64"] = base64.b64encode(payload).decode("ascii")
        return out

    attrs = indexer.node_attrs[id(obj)]
    if attrs:
        out["attrs"] = {key: _attr_str(value, indexer) for key, value in sorted(attrs, key=lambda kv: kv[0])}
    return out


def ascendc_save_json(obj):
    """Serialize an independent node graph to a TVM JSON text.

    Mirrors ``tbe.tvm.save_json``: one positional argument and returns a
    string; nothing is written to disk. Node indices are assigned in attribute
    declaration order; attributes are emitted in alphabetical order like the
    C++ ``std::map`` based ``AttrMap``.

    Raises
    ------
    TVMJsonError
        If a value cannot be mapped to the TVM JSON graph.
    """
    if obj is not None and not _is_graph_ref(obj):
        raise TVMJsonError("root must be a node/array/map, got %s" % type(obj).__name__)

    indexer = _Indexer()
    indexer.make_index(obj)

    graph = {}
    graph["root"] = indexer.index_of(obj)
    graph["nodes"] = [_build_node(item, indexer) for item in indexer.nodes]
    graph["b64ndarrays"] = [base64.b64encode(tensor_blob.serialized).decode("ascii") for tensor_blob in indexer.tensors]
    graph["attrs"] = {"tvm_version": TVM_VERSION}
    return json.dumps(graph, ensure_ascii=False, indent=2)
