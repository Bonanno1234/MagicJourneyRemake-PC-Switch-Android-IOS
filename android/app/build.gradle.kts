plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.bonano.magicjourney"
    compileSdk = 34

    defaultConfig {
        minSdk = 24
        targetSdk = 34
        versionCode = 191
        versionName = "1.9.1"

        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }
        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=gnu++17", "-O2", "-fno-exceptions", "-fno-rtti")
            }
        }
    }

    buildFeatures {
        buildConfig = true
    }

    flavorDimensions += "lang"
    productFlavors {
        create("vi") {
            dimension = "lang"
            applicationId = "com.bonano.tiendaodiennghia"
            buildConfigField("Boolean", "IS_EN", "false")
            resValue("string", "app_name", "Tiên Đào Diễn Nghĩa")
        }
        create("en") {
            dimension = "lang"
            applicationId = "com.bonano.magicjourney"
            buildConfigField("Boolean", "IS_EN", "true")
            resValue("string", "app_name", "Magic Journey")
        }
    }

    sourceSets {
        getByName("vi") {
            assets.srcDirs("src/vi/assets", "../../switch/romfs_vi")
        }
        getByName("en") {
            assets.srcDirs("src/en/assets", "../../switch/romfs_en")
        }
    }

    signingConfigs {
        create("release") {
            val ksPath = System.getenv("ANDROID_KEYSTORE_PATH") ?: "release.keystore"
            val ksFile = file(ksPath)
            if (ksFile.exists()) {
                storeFile = ksFile
                storePassword = System.getenv("ANDROID_KEYSTORE_PASS") ?: "bonano191"
                keyAlias = System.getenv("ANDROID_KEY_ALIAS") ?: "bonano"
                keyPassword = System.getenv("ANDROID_KEY_PASS") ?: "bonano191"
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            val relSign = signingConfigs.getByName("release")
            signingConfig = if (relSign.storeFile != null) relSign else signingConfigs.getByName("debug")
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.appcompat:appcompat:1.7.0")
}
