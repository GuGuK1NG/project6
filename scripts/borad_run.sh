set -e
RUN=${1:-run}
DEV=${2:-framebuffer}

cmake --build --preset arm
adb push build-arm/app /tmp/app < /dev/null
adb push build-arm/unittest /tmp/unittest < /dev/null

if [ "$RUN" = "run" ]; then
adb shell "chmod +x /tmp/app; /tmp/app $DEV" < /dev/null
adb shell "chmod +x /tmp/unittest; /tmp/unittest $DEV" < /dev/null
fi