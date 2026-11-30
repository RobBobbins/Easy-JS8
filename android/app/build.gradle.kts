import java.io.FileInputStream
import java.util.Properties
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.TimeZone

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("com.google.devtools.ksp")
}

android {
    namespace = "com.js8call.example"
    compileSdk = 36
    // Same NDK as js8core-lib: the app module strips the engine files' debug symbols with it (2026-11-25)
    ndkVersion = "27.3.13750724"

    defaultConfig {
        applicationId = "com.easyjs8.app"
        minSdk = 24 // Android 7.0: Galaxy S6 active (Rob, 2026-10-22); was 26
        targetSdk = 36 // Google Play requires Android 16 (API 36) from 31 Aug 2026 (2026-11-25; was 34)
        versionCode = 12 // 1.1.1; 11 was 1.1.0, 10 the first Google Play closed test upload (Rob, 2026-11-27; 9 not used)
        versionName = "1.1.1"
        // About page: the day this APK was built, UTC, in the clock's style (e.g. 2026 Oct 20)
        val buildDate = SimpleDateFormat("yyyy MMM dd", Locale.US)
            .apply { timeZone = TimeZone.getTimeZone("UTC") }.format(Date())
        buildConfigField("String", "BUILD_DATE", "\"$buildDate\"")

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    signingConfigs {
        create("release") {
            val keystorePropsFile = rootProject.file("keystore.properties")
            val envStoreFile = System.getenv("KEYSTORE_PATH") ?: System.getenv("JS8_KEYSTORE_FILE")
            val envStorePassword = System.getenv("KEYSTORE_PASSWORD") ?: System.getenv("JS8_KEYSTORE_PASSWORD")
            val envKeyAlias = System.getenv("KEY_ALIAS") ?: System.getenv("JS8_KEY_ALIAS")
            val envKeyPassword = System.getenv("KEY_PASSWORD") ?: System.getenv("JS8_KEY_PASSWORD")

            if (keystorePropsFile.exists()) {
                val props = Properties().apply {
                    FileInputStream(keystorePropsFile).use { load(it) }
                }
                props.getProperty("storeFile")?.let { storeFile = rootProject.file(it) }
                props.getProperty("storePassword")?.let { storePassword = it }
                props.getProperty("keyAlias")?.let { keyAlias = it }
                props.getProperty("keyPassword")?.let { keyPassword = it }
            } else if (!envStoreFile.isNullOrBlank()) {
                storeFile = rootProject.file(envStoreFile)
                envStorePassword?.let { storePassword = it }
                envKeyAlias?.let { keyAlias = it }
                envKeyPassword?.let { keyPassword = it }
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
            val releaseSigning = signingConfigs.findByName("release")
            if (releaseSigning != null &&
                releaseSigning.storeFile != null &&
                !releaseSigning.storePassword.isNullOrBlank() &&
                !releaseSigning.keyAlias.isNullOrBlank() &&
                !releaseSigning.keyPassword.isNullOrBlank()
            ) {
                signingConfig = releaseSigning
            } else {
                logger.warn(
                    "Release signing is not configured. Building an unsigned release APK. " +
                        "Set KEYSTORE_PATH, KEYSTORE_PASSWORD, KEY_ALIAS, KEY_PASSWORD " +
                        "(or JS8_* equivalents), or provide keystore.properties."
                )
            }
        }
    }

    // Engine files compressed in the download, 41 MB to 8 MB (Rob, 2026-10-31)
    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    buildFeatures {
        viewBinding = true
        buildConfig = true
    }
}

dependencies {
    // JS8Call core library
    implementation(project(":js8core-lib"))

    // AndroidX
    implementation("androidx.core:core-ktx:1.12.0")
    implementation("androidx.appcompat:appcompat:1.6.1")
    implementation("androidx.constraintlayout:constraintlayout:2.1.4")
    implementation("androidx.activity:activity-ktx:1.8.2")
    implementation("androidx.fragment:fragment-ktx:1.6.2")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.7.0")
    implementation("androidx.lifecycle:lifecycle-viewmodel-ktx:2.7.0")
    implementation("androidx.lifecycle:lifecycle-livedata-ktx:2.7.0")

    // Navigation
    implementation("androidx.navigation:navigation-fragment-ktx:2.7.6")
    implementation("androidx.navigation:navigation-ui-ktx:2.7.6")

    // RecyclerView
    implementation("androidx.recyclerview:recyclerview:1.3.2")

    // Material Design
    implementation("com.google.android.material:material:1.11.0")

    // Preferences
    implementation("androidx.preference:preference-ktx:1.2.1")

    // LocalBroadcastManager
    implementation("androidx.localbroadcastmanager:localbroadcastmanager:1.1.0")

    // Room Database
    implementation("androidx.room:room-runtime:2.6.1")
    implementation("androidx.room:room-ktx:2.6.1")
    ksp("androidx.room:room-compiler:2.6.1")

    // Testing
    testImplementation("junit:junit:4.13.2")
    testImplementation("androidx.arch.core:core-testing:2.2.0")
    androidTestImplementation("androidx.test.ext:junit:1.1.5")
    androidTestImplementation("androidx.test.espresso:espresso-core:3.5.1")
}
