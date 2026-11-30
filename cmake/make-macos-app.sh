#!/bin/sh
# make-macos-app.sh <build dir> <out dir> [version] [build number]: wraps <build dir>/evnova64 and its FFmpeg dylibs into
# "<out dir>/EV Nova Plus.app" (ad-hoc signed). Runs on macOS. The game's data stays beside the .app
# (PlatExeFolder looks there); the app opens .nplay files.
set -e
build=$1
out=$2
version=${3:-0.0.0}         # X.Y.Z (CFBundleShortVersionString)
build_number=${4:-0}        # the commit count (CFBundleVersion: Apple wants plain numbers)
app="$out/EV Nova Plus.app"

rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Frameworks" "$app/Contents/Resources"
cp "$build/evnova64" "$app/Contents/MacOS/"
cp "$build"/*.dylib "$app/Contents/Frameworks/"
# the dylibs are @rpath libraries; the program finds them in Frameworks
install_name_tool -add_rpath @executable_path/../Frameworks "$app/Contents/MacOS/evnova64"

cat > "$app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key>           <string>evnova64</string>
    <key>CFBundleIdentifier</key>           <string>io.github.xellzul.evplus</string>
    <key>CFBundleName</key>                 <string>EV Nova Plus</string>
    <key>CFBundleDisplayName</key>          <string>EV Nova Plus</string>
    <key>CFBundlePackageType</key>          <string>APPL</string>
    <key>CFBundleShortVersionString</key>   <string>$version</string>
    <key>CFBundleVersion</key>              <string>$build_number</string>
    <key>LSMinimumSystemVersion</key>       <string>11.0</string>
    <key>NSHighResolutionCapable</key>      <true/>
    <key>LSApplicationCategoryType</key>    <string>public.app-category.games</string>
    <key>CFBundleDocumentTypes</key>
    <array>
        <dict>
            <key>CFBundleTypeName</key>     <string>Play EV Nova</string>
            <key>CFBundleTypeRole</key>     <string>Viewer</string>
            <key>LSHandlerRank</key>        <string>Owner</string>
            <key>LSItemContentTypes</key>   <array><string>io.github.xellzul.evplus.nplay</string></array>
        </dict>
    </array>
    <key>UTExportedTypeDeclarations</key>
    <array>
        <dict>
            <key>UTTypeIdentifier</key>     <string>io.github.xellzul.evplus.nplay</string>
            <key>UTTypeDescription</key>    <string>Play EV Nova</string>
            <key>UTTypeConformsTo</key>     <array><string>public.data</string></array>
            <key>UTTypeTagSpecification</key>
            <dict>
                <key>public.filename-extension</key> <array><string>nplay</string></array>
            </dict>
        </dict>
    </array>
</dict>
</plist>
EOF

# Apple silicon runs only signed code; install_name_tool broke the linker's signature
codesign --force --sign - "$app/Contents/Frameworks/"*.dylib
codesign --force --sign - "$app"
