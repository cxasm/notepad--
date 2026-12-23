find_package(Qt5 REQUIRED COMPONENTS Test)

# Exercise the real editor and conversion dialog, excluding the application entry point.
set(ENCODING_TEST_SRC ${SRC})
list(REMOVE_ITEM ENCODING_TEST_SRC ${PROJECT_SOURCE_DIR}/src/main.cpp)
add_executable(encoding_test
    encoding_test.cpp
    ${ENCODING_TEST_SRC}
    ${UI_SRC}
    ${PROJECT_SOURCE_DIR}/src/RealCompare.qrc
)
target_include_directories(encoding_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/cceditor
)
target_link_libraries(encoding_test PRIVATE
    qscint Qt5::Test Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Concurrent
    Qt5::Network Qt5::PrintSupport Qt5::XmlPatterns
)
add_test(NAME encoding_test COMMAND encoding_test)
set_tests_properties(encoding_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
