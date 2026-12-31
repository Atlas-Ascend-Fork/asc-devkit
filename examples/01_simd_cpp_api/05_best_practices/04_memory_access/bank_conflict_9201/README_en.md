# UB Bank Conflict Verification and Analysis (920R1 Architecture)

## UB Memory Structure

- In DaVinciCoreV920R1, the UB size is 384KB;
- There are 32 **banks**, organized into 8 **bank groups**, each bank group contains 4 banks (`bank_id` = 0, 1, 2, 3);
- Each bank consists of 384 rows (`BANK_DEPTH = 384`), each row is 32B (`BANK_WIDTH = 32B`), i.e., each bank is 12KB;
- Each bank group supports at most 2R or 2W or 1R1W simultaneously.
- Same `bank_number` means the same bank; same `bank_group_id` means the same bank group.

Key differences from 3510 architecture:

- 3510 has 2 banks per BG; 920R1 has **4 banks per BG**;
- 3510 BANK_DEPTH=512; 920R1 BANK_DEPTH=384;
- 3510 uses 18-bit address; 920R1 uses **19-bit address**;
- 3510 has 4 subbanks per bank (8B each); 920R1 has **2 subbanks per bank** (16B each).

## UB Address Encoding

`UB_ADDR[18:0] = { DEPTH[8:0], BANK[1:0], BG[2:0], SUBBANK[0:0], SUBBANK_WIDTH[3:0] }`

| Field | DEPTH[8:0] | BANK[1:0] | BG[2:0] | SUBBANK[0:0] | SUBBANK_WIDTH[3:0] |
| --- | --- | --- | --- | --- | --- |
| Bits | 9 bits | 2 bits | 3 bits | 1 bit | 4 bits |
| Meaning | row_id | bank_id | bank_group_id | subbank_id | offset within subbank (16B) |

## Bank Conflict Rules

### Non-Gather/Scatter Access

Conflict is judged at **Bank granularity**: only accessing the **same Bank** causes Bank conflict.

- Same BG, different Bank → **no conflict**
- Same Bank → **conflict**

Each BG supports max 2R or 2W or 1R1W. Exceeding this causes BG capacity conflict.

> **Key advantage over 3510**: With 4 banks per BG, 2R1W operations can place src0, src1, dst in 3 different Banks (e.g., BANK0, BANK1, BANK2) to **eliminate Bank conflict**.

### Gather/Scatter Access

Conflict occurs when accessing the **same subbank** or **same subbank ID** within the same Bank Group.

## Test Scenarios

14 cases covering continuous aligned load/store, gather/scatter, and non-continuous DataCopy patterns. See [README.md](./README.md) for detailed analysis.

## Build and Run

```bash
export SCENARIO_NUM=1          # Valid: 1-14
mkdir -p build && cd build
cmake .. -DSCENARIO_NUM=${SCENARIO_NUM}
make -j
python3 ../scripts/gen_data.py --case ${SCENARIO_NUM}
./demo
python3 ../scripts/verify_result.py output/output_z.bin output/golden.bin
```

## CMake Options

| Option | Value | Description |
|:----:|:------:|:----|
| `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | NPU architecture |
| `SCENARIO_NUM` | 1-14 | Test scenario |
