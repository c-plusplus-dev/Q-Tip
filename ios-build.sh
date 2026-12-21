cmake -S . -B build-ios-simulator \
    -G Xcode \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_SYSROOT=iphonesimulator \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 \
    -DQTIP_BUILD_EXAMPLES=OFF \
    -DQTIP_INSTALL=OFF && \
cmake --build build-ios-simulator \
    --config Debug \
    --target QTipIOSExample -- -quiet && \
open build-ios-simulator/QTip.xcodeproj
