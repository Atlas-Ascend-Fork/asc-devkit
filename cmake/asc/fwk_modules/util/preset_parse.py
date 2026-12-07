#!/usr/bin/env python
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import json
import sys
import os


def read_json(file):
    with open(file, "r") as fd:
        config = json.load(fd)
    return config


def get_config_opts(file):
    presets = read_json(file).get("configurePresets", [])
    arguments = []
    for preset in presets:
        variables = preset.get("cacheVariables")
        if variables is None:
            continue
        for name, setting in variables.items():
            if setting is None:
                continue
            if isinstance(setting, dict):
                setting = setting["value"]
            elif not isinstance(setting, (str, bool)):
                raise TypeError(f"Unsupported cacheVariables entry for {name}")
            arguments.append(f"-D{name}={setting}")

    options = " ".join(arguments)
    if arguments:
        options += " "
    source_dir = os.path.abspath(os.path.dirname(file))
    print(options.replace("${sourceDir}", source_dir))


if __name__ == "__main__":
    get_config_opts(sys.argv[1])
