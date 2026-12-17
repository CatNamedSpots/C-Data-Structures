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
cds_add_test(test_arena memory/test_arena.c memory)

# Substitute the backing allocator in a separate arena object for failure tests.
add_library(cds_test_arena OBJECT ../src/core/memory/arena.c)
target_link_libraries(cds_test_arena PRIVATE cds)
target_compile_definitions(cds_test_arena PRIVATE
    cds_allocator_default=cds_test_arena_backing_allocator
)
cds_add_test(test_arena_failures memory/test_arena_failures.c memory)
target_sources(test_arena_failures PRIVATE $<TARGET_OBJECTS:cds_test_arena>)

# GNU-compatible Linux linkers can inject failures into the real heap backend.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    cds_add_test(test_heap_failures memory/test_heap_failures.c memory)
    target_link_options(test_heap_failures PRIVATE "LINKER:--wrap=malloc,--wrap=realloc")
endif()

cds_add_test(test_allocator_sequences memory/test_allocator_sequences.c memory)

cds_add_test(test_span storage/test_span.c storage)
cds_add_test(test_buffer storage/test_buffer.c storage)

# Substitute a tracking allocator to exercise both allocation failures.
add_library(cds_test_buffer OBJECT ../src/core/storage/buffer.c)
target_link_libraries(cds_test_buffer PRIVATE cds)
target_compile_definitions(cds_test_buffer PRIVATE
    cds_allocator_default=cds_test_buffer_allocator
)
cds_add_test(test_buffer_failures storage/test_buffer_failures.c storage)
target_sources(test_buffer_failures PRIVATE $<TARGET_OBJECTS:cds_test_buffer>)
