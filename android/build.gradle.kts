// Top-level build file. AGP 9 compiles Kotlin itself (built-in Kotlin), so
// there is no kotlin-android plugin; the Compose plugin sets the Kotlin version.
plugins {
    id("com.android.application") version "9.2.0" apply false
    id("com.android.library") version "9.2.0" apply false
    id("org.jetbrains.kotlin.plugin.compose") version "2.2.10" apply false
}
