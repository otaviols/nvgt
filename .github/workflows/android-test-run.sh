#!/bin/bash
# Run by android-test.yml inside the emulator step: install the test APK, start it, wait for the result file it writes, and pass only on PASS.
set -u
apk=test/android/asset_paths.apk
adb root >/dev/null 2>&1; sleep 3; adb wait-for-device
adb install -r "$apk" || { echo "install failed"; exit 1; }
adb logcat -c
adb shell monkey -p "$APP_ID" -c android.intent.category.LAUNCHER 1 >/dev/null
result=""
for i in $(seq 1 90); do
	result=$(adb shell "find /data/data/$APP_ID /data/user/0/$APP_ID -name asset_paths_result.txt 2>/dev/null | head -n 1")
	[ -n "$result" ] && break
	sleep 2
done
adb logcat -d > android_logcat.txt
if [ -z "$result" ]; then
	echo "the app wrote no result in 180 s; the end of the log:"
	tail -n 80 android_logcat.txt
	exit 1
fi
adb shell cat "$result" | tr -d '\r' > android_result.txt
cat android_result.txt
grep -qx PASS android_result.txt
