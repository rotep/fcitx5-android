plugins {
    id("org.fcitx.fcitx5.android.app-convention")
    id("org.fcitx.fcitx5.android.plugin-app-convention")
    id("org.fcitx.fcitx5.android.native-app-convention")
    id("org.fcitx.fcitx5.android.build-metadata")
    id("org.fcitx.fcitx5.android.data-descriptor")
    id("org.fcitx.fcitx5.android.fcitx-component")
}

android {
    splits.abi {
        reset()
        include("arm64-v8a")
    }
    namespace = "org.fcitx.fcitx5.android.plugin.meltype"

    defaultConfig {
        minSdk = 26
        applicationId = "org.fcitx.fcitx5.android.plugin.meltype"

        @Suppress("UnstableApiUsage")
        externalNativeBuild {
            cmake {
                targets(
                    "meltype"
                )
            }
        }
    }

    buildFeatures {
        resValues = true
    }

    buildTypes {
        release {
            resValue("string", "app_name", "@string/app_name_release")
            proguardFile("proguard-rules.pro")
        }
        debug {
            resValue("string", "app_name", "@string/app_name_debug")
        }
    }

    packaging {
        jniLibs {
            // Keep native-app-convention extraction for Fcitx's nativeLibraryDir lookup.
            excludes += setOf(
                "**/libc++_shared.so",
                "**/libFcitx5*"
            )
        }
    }
}

dependencies {
    implementation(project(":lib:fcitx5"))
    implementation(project(":lib:plugin-base"))
}

// The shared convention fixes arm64 at 112. Only bump this plugin.
androidComponents.onVariants { variant ->
    variant.outputs.forEach { output ->
        if (output.filters.any { it.identifier == "arm64-v8a" }) {
            output.versionCode.set(142)
        }
    }
}

tasks.named("preBuild") {
    doFirst {
        val libs = file("src/main/jniLibs")
        check(libs.resolve("arm64-v8a/libMeltypeNative.so").isFile) {
            "Run bash plugin/meltype/native/build-meltype-core.sh on Linux first"
        }
        check(libs.resolve("arm64-v8a/libmeltype_mozc.so").isFile &&
            file("src/main/assets/usr/share/fcitx5/meltype/mozc.data").isFile) {
            "Run plugin/meltype/native/build-mozc-bridge.sh first"
        }
        check(libs.walkTopDown().none { it.name == "libmeltype_p0b.so" }) {
            "Remove the obsolete P0-b library"
        }
    }
}
