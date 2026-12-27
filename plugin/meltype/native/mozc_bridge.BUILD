
mozc_cc_library(
    name = "meltype_bridge",
    srcs = ["mozc_bridge.cc"],
    hdrs = ["mozc_bridge.h"],
    copts = ["-fexceptions"],
    alwayslink = True,
    deps = [
        "//base:mmap",
        "//base:system_util",
        "//base:util",
        "//data_manager",
        "//data_manager:dataset_reader",
        "//engine",
        "//protocol:candidate_window_cc_proto",
        "//protocol:commands_cc_proto",
        "//protocol:config_cc_proto",
        "//protocol:user_dictionary_storage_cc_proto",
        "//session:session_handler",
    ],
)

mozc_cc_binary(
    name = "meltype_test",
    srcs = ["mozc_bridge_test.cc"],
    deps = [":meltype_bridge"],
)

mozc_cc_binary(
    name = "libmeltype_mozc.so",
    linkshared = True,
    linkstatic = True,
    additional_linker_inputs = ["meltype.map"],
    linkopts = [
        "-llog",
        "-Wl,-z,start-stop-visibility=hidden",
        "-Wl,-soname,libmeltype_mozc.so",
        "-Wl,-z,max-page-size=16384",
        "-Wl,--version-script=$(location meltype.map)",
    ],
    deps = [":meltype_bridge"],
)

cross_build_binary(
    name = "meltype.arm64",
    cpu = "arm64-v8a",
    platform = ":arm64-v8a",
    target = ":libmeltype_mozc.so",
)
