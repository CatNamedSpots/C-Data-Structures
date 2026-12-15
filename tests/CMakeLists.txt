include(FetchContent)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.1
)

FetchContent_MakeAvailable(unity)

function(cds_add_test name source category)
    add_executable(${name} ${source})

    target_link_libraries(${name} PRIVATE
        cds
        unity
    )

    add_test(
        NAME ${category}.${name}
        COMMAND ${name}
    )

    set_tests_properties(
        ${category}.${name}
        PROPERTIES LABELS "${category}"
    )
endfunction()

cds_add_test(test_status core/test_status.c core)

cds_add_test(test_allocator memory/test_allocator.c memory)
