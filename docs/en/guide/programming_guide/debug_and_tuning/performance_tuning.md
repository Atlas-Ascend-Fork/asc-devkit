# Performance Tuning<a name="ZH-CN_TOPIC_0000002529073929"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:57:17.311Z pushedAt=2026-12-29T02:20:27.220Z nl=2 -->

## Performance Collection and Analysis Tool<a name="section20894115120010"></a>

After an executable program is generated through compilation with the BiSheng Compiler, use the msOpProf tool to collect the performance data of Ascend C operators executed on the AI processor for fine-grained performance tuning.

The [msOpProf tool](https://gitcode.com/Ascend/msopprof/blob/26.3.0/docs/en/user_guide/msopprof_user_guide.md) provides two usage modes, msopprof and msopprof simulator, to help users locate anomalies in operator memory, operator code, and operator instructions, enabling comprehensive operator tuning. For details about the two usage modes, see Table 1.

**Table 1** Function description of msopprof and msopprof simulator

| Function Name | Scenario | Usage | Displayed Graph |
|--|--|--| -- |
| msopprof | Applicable to on-board performance analysis (performance analysis in the actual running environment), helping you locate operator memory and performance bottlenecks. | Directly analyzes running operators without additional configuration, suitable for quickly locating operator performance issues in the on-board environment. | Compute memory heatmap<br>Roofline bottleneck analysis graph<br>Cache heatmap<br>General-purpose pipeline graph<br>Operator code hotspot graph |
|msopprof simulator| Applicable to simulation performance analysis, helping you analyze operator instructions and code hotspot issues. |Requires reference to the msopprof simulator configuration, configuring environment variables (such as LD_LIBRARY_PATH) and compilation options (such as adding -g to generate debugging information), suitable for detailed analysis of operator behavior in the simulation environment.|Instruction pipeline graph<br>Operator code hotspot graph<br>Memory path throughput rate waveform graph|

## On-Board Performance Analysis in the NPU Domain<a name="section107378341021"></a>

After the operator program is compiled by the BiSheng Compiler to generate an executable program, you can use msOpProf to collect performance data on the NPU. Taking the SIMD programming scenario as an example, the general steps for collecting on-board performance data using the msOpProf tool are as follows:

1. Refer to [AI Core SIMD Compilation](../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md) to compile the add operator sample and generate an executable file.

    The value after **dav-** is the NPU architecture version. Replace it with the actual value. For the architecture version corresponding to each product model, see the [mapping table](../language_extension/simd_builtin_keywords.md#npu-arch).

    ```bash
    bisheng add_custom.asc -o add_custom --npu-arch=dav-2201   
    ```

2. Use msOpProf to call the operator executable file for performance collection.

    ```bash
    msopprof ./add_custom
    ```

3. View the performance data to identify the current operator performance bottleneck.

    ```text
    Example of the performance data folder structure:
    OPPROF_{timestamp}_XXX
    ├──dump                       # Raw performance data, which you do not need to pay attention to
    ├──ArithmeticUtilization.csv  # Proportion of cube/vector instruction cycles. Optimize the operator logic to reduce redundant compute instructions.
    ├──L2Cache.csv                # L2 Cache hit rate, which affects MTE2. Plan the data movement logic properly to increase the hit rate.
    ├──Memory.csv                 # Read/write bandwidth rate of Unified Buffer (UB), L1, and main memory, in GB/s
    ├──MemoryL0.csv               # Read/write bandwidth rate of L0A, L0B, and L0C, in GB/s
    ├──MemoryUB.csv               # Read/write bandwidth rate from Vector and Scalar to UB, in GB/s
    ├──OpBasicInfo.csv            # Basic operator information
    ├──PipeUtilization.csv        # Time consumption and proportion of pipe instructions. It is recommended to optimize the data transfer logic to improve bandwidth utilization.
    ├──ResourceConflictRatio.csv  # Proportion of bank group conflicts, bank conflicts, and resource conflict rates on the UB among all instructions. It is recommended to reduce/avoid read/write conflicts on the same bank or read-read conflicts on the same bank group.
    └──visualize_data.bin         # File presented by MindStudio Insight
    ```
    
**Table 2** msopprof files<a name="table244174535419"></a>

| Name | Description |
|--|--|
| dump folder | Raw performance data. Users do not need to pay attention to it. |
| ArithmeticUtilization.csv | Time consumption and proportion of Cube and Vector instructions. For details, see ArithmeticUtilization (time consumption and proportion of Cube and Vector instructions). |
| L2Cache.csv | L2 Cache hit rate. For details, see L2Cache (L2 Cache hit rate). |
| Memory.csv | Read/write bandwidth rate collected from UB/L1/L2/main memory. For details, see Memory (memory read/write bandwidth rate). |
| MemoryL0.csv | Read/write bandwidth rate collected from L0A/L0B/L0C. For details, see MemoryL0 (L0 read/write bandwidth rate). |
| MemoryUB.csv | UB read/write bandwidth rate collected from mte/vector/scalar. For details, see MemoryUB (UB read/write bandwidth rate). |
| PipeUtilization.csv | Time consumption and proportion of computation units and transfer units. For details, see PipeUtilization (time consumption and proportion of computation units and transfer units). |
| ResourceConflictRatio.csv | Proportion of bank group conflicts, bank conflicts, and resource conflicts on the UB among all instructions. For details, see ResourceConflictRatio (resource conflict proportion). |
| OpBasicInfo.csv | Operator basic information, including the operator name, block dim, and time consumption. For details, see OpBasicInfo (operator basic information). |
| visualize_data.bin | Visualization presentation file of operator basic information, computation unit load, hotspot functions, and Roofline bottleneck analysis. visualize_data.bin can be visualized through the MindStudio Insight tool. |
| trace.json | Visualization presentation file of the compute-communication pipeline. For details about the Chrome browser, see the compute pipeline chart. |

For the SIMT programming scenario, you only need to follow the [AI Core SIMT Compilation](../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md) guide to compile the operator code. After the executable file is generated, use the msOpProf tool to run the program by following step 2 and step 3 above to obtain the performance data of operator execution.

## NPU Domain Simulation Performance Analysis<a name="section75259502193"></a>

On non-Ascend devices, an executable program is generated after simulation compilation using the BiSheng Compiler, and performance pipeline simulation can be completed through msopprof simulator. Currently, only the SIMD programming scenario is supported; the SIMT programming scenario is not supported.

- **Simulation compilation of operators through CMake**
  - Flexibly control whether simulation compilation is enabled for different targets. Modify **CMakeLists.txt** and use target\_link\_libraries and target\_link\_directories to manually configure the link libraries and paths:

      ```cmake
      find_package(ASC REQUIRED)
      project(kernel_samples LANGUAGES ASC)
        
      add_executable(demo
          add_custom.asc
      )
        
      set_target_properties(demo PROPERTIES 
          LINK_FLAGS "-Wl,--disable-new-dtags"  ## Because the simulation library depends on other non-linked .so files in the current directory, enable RPATH to pass the dependency directory.
      )
        
      target_link_libraries(demo PRIVATE
          runtime_camodel npu_drv_camodel  ## .so files to be linked for simulation compilation.
          m
      )
        
      # Replace ${INSTALL_DIR} with the path where CANN software is stored after installation. For example, if you install it as the root user, the default storage path is /usr/local/Ascend/cann.
      target_link_directories(demo PRIVATE
          ${INSTALL_DIR}/tools/simulator/dav_2201/lib  ##Directory where the simulation library is located. The dav_2201 directory name is related to the chip version. 
      )
        
      target_compile_options(demo PRIVATE
          $<$<COMPILE_LANGUAGE:ASC>: --npu-arch=dav-2201>
      )
      ```

      The relationship between the directory where the simulation library is located and the NPU architecture version number is as follows. The directory name uses an **underscore** to connect "dav" and the architecture version number.

      The libraries that simulation compilation depends on are described as follows. When simulation compilation is enabled, they need to be linked first to ensure that the symbols of the simulation library are used preferentially, preventing exceptions such as runtime coredump.

      **Table 3** Simulation compilation dependency libraries<a name="table84131311195116"></a>

      | Name | Description |
      |--|--|
      | libruntime_camodel.so | camodel simulation runtime library, which provides runtime function support for the NPU operator simulation environment. |
      | libnpu_drv_camodel.so | Simulation driver library, which stubs the real driver interfaces, simulates the real NPU driver behavior, and provides interface simulation delivered by hardware. |

  - Enable simulation compilation uniformly by passing the variables **CMAKE\_ASC\_RUN\_MODE** and **CMAKE\_ASC\_ARCHITECTURES** to CMake. The following is an example command:

      **sim** indicates that simulation compilation is enabled. The value after **dav-** is the NPU architecture version. Set it based on the actual situation.

      ```bash
      cmake -B build -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-2201
      ```

      >[!NOTE] Note
      > Passing variables to CMake through the command line takes effect globally and enables sim mode for all targets in the **CMakeLists**.

- **Build the operator executable program through simulation compilation on the command line**

    ```bash
    # Compile the operator: bisheng  [operator source file] -o [output artifact name] --npu-arch=[NPU architecture version], --run-mode=sim
    bisheng add_custom.asc -o add_custom --npu-arch=dav-2201 --run-mode=sim   

    ```

- **Performance pipeline simulation**

    Use msopprof simulator and obtain the simulation data.

    ```bash
    msopprof simulator --soc-version=Ascendxxxyy ./add_custom
    ```
    
    Simulation data description

    ```text
    OPPROF_{timestamp}_XXX
    ├──dump                    # Raw performance data. No user attention required
    └──simulator               # Operator basics
       ├──core0.cubecore0
       ├──...
       ├──core23.cubecore0
       ├──trace.json           # File for presentation in Edge/Chrome Trace Viewer/Perfetto
       └──visualize_data.bin   # File for presentation in MindStudio Insight
    ```

**Table 4** msopprof simulator files

| Name | Description |
|--|--|
| dump folder | Folder that stores the dump data generated by the original simulation. |
| core*_code_exe.csv | Time consumed by each code line. * indicates cores 0 to n. This file helps you quickly identify the most time-consuming part of the code you write. For details, see the code line time-consumption data file. |
| core*_instr_exe.csv|  Detailed information about code instructions. * indicates cores 0 to n. This file helps you quickly identify the most time-consuming instructions. For details, see the code instruction information file. |
| visualize_data.bin | File that visually presents information such as simulation pipeline diagrams and simulation hotspot functions.
|trace.json | Simulation instruction pipeline diagram file, including the subfile of each core and the summary file of all cores. For details, see the instruction pipeline diagram and memory path throughput waveform diagram. |

For more details, see [msOpProf User Guide](https://gitcode.com/Ascend/msopprof/blob/26.3.0/docs/en/user_guide/msopprof_user_guide.md).
