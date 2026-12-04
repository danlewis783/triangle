cmake_minimum_required(VERSION 3.21)

set(outputs A.1.node A.1.ele A.1.poly)
file(MAKE_DIRECTORY "${output_dir}")
file(COPY_FILE "${sample}" "${output_dir}/A.poly" ONLY_IF_DIFFERENT)
foreach(output IN LISTS outputs)
    file(REMOVE "${output_dir}/${output}")
endforeach()

execute_process(COMMAND "${mesher}" ${switches} A.poly
    WORKING_DIRECTORY "${output_dir}"
    COMMAND_ERROR_IS_FATAL ANY)

foreach(output IN LISTS outputs)
    if(NOT EXISTS "${output_dir}/${output}")
        message(SEND_ERROR "Missing mesh output: ${output_dir}/${output}")
    endif()
endforeach()
