# 在构建期以「可配置严格度」运行模块环检查：
#   默认（DGLAB_STRICT_MODULE_CYCLES=ON）直接失败——环已清零，回归必须挡住；
#   传 -DDGLAB_STRICT_MODULE_CYCLES=OFF 只打印警告，仅用于临时排查。
# 环的成因、清零判据与台账见 docs/architecture.md 的分类台账（阶段 12 条目）。
foreach(var PY SCRIPT STRICT)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "CheckModuleCycles.cmake 需要 -D${var}=...")
    endif()
endforeach()

execute_process(
    COMMAND ${PY} ${SCRIPT}
    RESULT_VARIABLE _rc
    OUTPUT_VARIABLE _out
    ERROR_VARIABLE _err
)
if(_out)
    message(STATUS "${_out}")
endif()
if(_err)
    message(STATUS "${_err}")
endif()
if(NOT _rc EQUAL 0)
    if(STRICT)
        message(FATAL_ERROR "模块依赖图存在循环依赖（见 docs/architecture.md 分类台账的阶段 12 条目）")
    endif()
    message(WARNING
        "模块依赖图存在循环依赖：Ninja 生成器会因此构建失败（VS 生成器不报）。"
        "已知条目与清零判据见 docs/architecture.md 的分类台账（阶段 12）；"
        "本次因 -DDGLAB_STRICT_MODULE_CYCLES=OFF 只告警，默认值是 ON。")
endif()
