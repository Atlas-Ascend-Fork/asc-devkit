# Graph Compilation and Execution<a name="ZH-CN_TOPIC_0000001920158120"></a>

<!-- md-trans-meta sourceCommit=f0cd7d0161844aa7595c9afb4b13ff5f89f7a7e7 translatedAt=2026-12-07T05:09:19.631Z pushedAt=2026-12-28T11:32:46.875Z nl=2 -->

This section uses a single-operator model execution example to introduce the graph compilation and graph execution process in graph mode. Single-operator model execution refers to executing operators based on the graph IR. First compile the operators (for example, use the ATC tool to compile the single-operator description file defined by Ascend IR into an operator OM model file), then call ACL APIs to load the operator model, and finally call ACL APIs to execute the operators.

## Environment Requirements<a name="zh-cn_topic_0000001541959061_section19582183344920"></a>

- You have completed the installation of the CANN driver and software and configured the basic environment variables required by the CANN software by referring to [Environment Setup](../../../getting_started/environment_setup.md).

    After installing the CANN software, when you use the CANN running user to compile and run, log in to the environment as the CANN running user and run the `source ${INSTALL_DIR}/set_env.sh` command to set the environment variables. Replace `${INSTALL_DIR}` with the storage path of the CANN software after installation. For example, if the software is installed by the root user, the default storage path after installation is /usr/local/Ascend/cann.

- You have completed the development and deployment of operators by referring to [Aclnn Operator Engineering Development](../aclnn_operator_development/overview.md).

## Preparing the Verification Code Project<a name="zh-cn_topic_0000001541959061_section2021523012501"></a>

The directory structure of the code project is as follows. You can click [here](../../../../../../examples/01_simd_cpp_api/02_features/99_acl_based/01_acl_invocation/aclop_invocation) to obtain the complete sample of the sample project:

```text
├── aclop_invocation
│   ├── add_custom.json                   // Operator description file, used to construct the single-operator model file
│   ├── CMakeLists.txt
│   ├── main.cpp                          // Load and execute the single-operator om model, and validate the compute result.
│   └── scripts
│       └── gen_data.py                   // Generate the input data and the expected result required for precision validation.
```

## Generating a Single-Operator Offline Model File<a name="section17164152011141"></a>

1. Create a static-shape single-operator description file **add\_custom.json** to describe the input, output, and attributes of the operator.

    The following is an example of the description file of the AddCustom static-shape operator:

    ```json
    [
        {
            "op": "AddCustom",
            "input_desc": [
                {
                    "name": "x",
                    "param_type": "required",
                    "format": "ND",
                    "shape": [8, 2048],
                    "type": "float16"
                },
                {
                    "name": "y",
                    "param_type": "required",
                    "format":"ND",
                    "shape": [8, 2048],
                    "type": "float16"
                }
            ],
            "output_desc": [
                {
                    "name": "z",
                    "param_type": "required",
                    "format":  "ND",
                    "shape": [8, 2048],
                    "type": "float16"
                }
            ]
        }
    ]
    ```

2. Use the ATC tool to compile the operator description file into a single-operator model file (a `\*.om` file). Run the following command in the root directory of the sample project to enter the build directory, where data and .om files are generated so that they are located in the same directory as the subsequently compiled executable. `scripts/gen_data.py` depends on NumPy, so ensure that NumPy is installed in your Python environment before running it.

    ```bash
    mkdir -p build && cd build
    python3 ../scripts/gen_data.py
    atc --singleop=../add_custom.json --output=. --soc_version=<soc_version>
    ```

    `gen_data.py` generates `input/input0.bin`, `input/input1.bin`, and `output/golden.bin` in the current build directory. The first two files are the operator inputs, and `golden.bin` is the expected addition result. The verification program reads these three files to perform the computation and accuracy comparison.

    Key parameters are described as follows:

   - --singleop: path of the single-operator description file (in JSON format).
   - --output: directory for storing the om model file.
   - --soc\_version: model of the AI processor. Replace it with the actual value based on your environment.

    After the preceding command is executed, an offline model file with the \*.om suffix is generated in the directory specified by the output parameter.

## Writing Verification Code<a name="zh-cn_topic_0000001541959061_section1862016464513"></a>

You can refer to the following sample to write the code logic for loading and executing a single operator.

The following sample codes show the key steps. They are for reference only and cannot be directly copied, compiled, and run. After calling an API, add branches for exception handling and record error logs and prompt logs. These are not listed one by one here.

```cpp
// 1. Initialize
CHECK_ACL(aclInit(nullptr));

// 2. Allocate runtime management resources
const int32_t deviceId = 0;
CHECK_ACL(aclrtSetDevice(deviceId));

// 3. Load the single-operator model file (*.om file)
CHECK_ACL(aclopSetModelDir("."));

// 4. Set the operator input, apply for memory, and then read the input data and save it to the applied memory
// ......

// 5. Create a stream
aclrtStream stream = nullptr;
aclrtCreateStream(&stream);

// 6. Execute the operator
// opType indicates the operator type name, for example, AddCustom
// inputDesc.size() indicates the number of operator inputs, for example, the AddCustom operator has two inputs
// inputDesc.data() indicates the array of input tensor descriptions of the operator, describing the format, shape, and data type of each input.
// inputBuffers.data() indicates the input tensor data of the operator.
// outputDesc.size() indicates the number of operator outputs. For example, the AddCustom operator has one output.
// outputDesc.data() indicates the array of output tensor descriptions of the operator, describing the format, shape, and data type of each output.
// outputBuffers.data() indicates the output tensor data of the operator.
// opAttr indicates the operator attributes. If the operator has no attributes, you still need to call aclopCreateAttr to create data of the aclopAttr type.
// stream is used to maintain the execution order of some asynchronous operations.

CHECK_ACL(aclopExecuteV2(opType, inputDesc.size(), inputDesc.data(), inputBuffers.data(),
                             outputDesc.size(), outputDesc.data(), outputBuffers.data(), opAttr, stream));


// 7. Block the application until all tasks in the specified stream are complete.
aclrtSynchronizeStream(stream);

// 8. Process the output data after the operator is executed, for example, display it on the screen or write it to a file. Implement this based on the actual situation.
// ......

// 9. Release the stream.
aclrtDestroyStream(stream);

// 10. Release the runtime management resources.
aclRet = aclrtResetDevice(deviceId);
aclRet = aclFinalize();

// ....
```

## Running and Verification<a name="zh-cn_topic_0000001541959061_section236513711532"></a>

1. On the development environment, set the environment variables to configure the paths of the header files and library files that the single-operator verification program depends on for compilation. The following is an example of setting the environment variables. Replace `${INSTALL_DIR}` with the storage path of the CANN software after installation. For example, if you install the software as the root user, the default storage path after installation is /usr/local/Ascend/cann. {arch-os} indicates the architecture and OS of the running environment, where arch indicates the OS architecture and os indicates the OS, for example, x86\_64-linux.

    ```bash
    export DDK_PATH=${INSTALL_DIR}
    export NPU_HOST_LIB=${INSTALL_DIR}/{arch-os}/devlib
    ```

2. Compile the sample project to generate the single-operator verification executable file.
   1. Switch to the root directory of the sample project, and then run the following command in the root directory to create a directory for storing compilation files, for example, create a directory named **build**.

       **mkdir -p build**

   2. Enter the **build** directory and run the cmake compilation command to generate the compilation files.

       The following is an example of the command:

       **cd build**

       **cmake ..**

   3. Run the following command to generate the executable file.

       **make**

       The executable file **execute\_add\_op** is generated in the **build** directory.

3. Execute the single operator.
   1. Copy the following files and directories from the build directory of the sample project in the development environment to the same directory in the runtime environment:

       ```text
       ├── execute_add_op
       ├── *.om
       ├── input
       │   ├── input0.bin
       │   └── input1.bin
       └── output
           └── golden.bin
       ```

       Note: If your development environment is also the operating environment, you can skip this copy operation.

   2. Log in to the runtime environment as the running user and configure the environment variables for CANN and the custom operator package. The following uses the default CANN installation path and the `customize` operator package of the sample as an example. Modify `INSTALL_DIR` based on the runtime environment. If the operator package is installed in a custom path, change `OPP_INSTALL_DIR` to the directory specified by `--install-path` during installation.

       ```bash
       INSTALL_DIR=/usr/local/Ascend/cann
       OPP_INSTALL_DIR=${INSTALL_DIR}/opp
       source ${INSTALL_DIR}/set_env.sh
       source ${OPP_INSTALL_DIR}/vendors/customize/bin/set_env.bash
       ```

   3. Switch to the directory where the above files and directories are stored, and run the verification program. The program looks for the .om model, input data, and expected result files in the current working directory.

       ```bash
       chmod +x execute_add_op
       ./execute_add_op
       ```

       If "test pass" is displayed, the execution is successful.
