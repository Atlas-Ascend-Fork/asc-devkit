#!/usr/bin/env bash
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: bash $0 /path/to/demo" >&2
    exit 2
fi

# Zero Q/K and nonzero V make every row a causal prefix mean. The demo checks
# all rows against its independent host reference, including both AIV halves.
for seq_len in 127 128 129 255 256 257; do
    "$1" "1,1,${seq_len},128" 1 3
done

# Reuse pipeline slots across KV tiles and tasks on multiple cores/heads.
"$1" 1,2,769,128 2 4
"$1" 1,2,257,128 2 0 -0.25
echo "PASS: 8 causal-mask cases"
