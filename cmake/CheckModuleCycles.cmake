# 在构建期以「可配置严格度」运行模块环检查：
#   默认（DGLAB_STRICT_MODULE_CYCLES=OFF）只打印警告，保证本地 VS 生成器构建不被已知的环卡住；
#   CI 传 -DDGLAB_STRICT_MODULE_CYCLES=ON 时直接失败。
# 环本身记录在 docs/architecture.md 的分类台账（阶段 12），清零判据见该条。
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
        "CI 用 -DDGLAB_STRICT_MODULE_CYCLES=ON 把这条当失败处理。")
endif()
