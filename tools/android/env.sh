# Source this before an Android build: . tools/android/env.sh
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}"
ANDROID_NDK_HOME="$(ls -d "$ANDROID_HOME"/ndk/29.* 2>/dev/null | sort -V | tail -1)"
export ANDROID_NDK_HOME
# JDK 17 or 21. Android's d8 refuses the classes of a newer one, such as the JDK 25 of a new Android Studio.
export JAVA_HOME="${ANDROID_JAVA_HOME:-/usr/lib/jvm/temurin-17-jdk}"
export PATH="$JAVA_HOME/bin:$PATH"
[ -n "$ANDROID_NDK_HOME" ] || echo "env.sh: install the NDK 29 (Clang 20 or newer)" >&2
