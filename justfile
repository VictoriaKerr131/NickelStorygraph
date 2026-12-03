set dotenv-load

export VERSION := "1.0.2"

[group('helpers')]
default:
  @{{ just_executable() }} --list --justfile {{ justfile() }}

# Prepare the toolchain docker image
[group('build')]
build-tc:
  docker build .forgejo/nickeltc --build-arg UID=$(id --user) --build-arg GID=$(id --group) --tag strayrose/nickeltc

# Render modified svgs to png
[group('build')]
[working-directory('hook/res')]
build-res:
  #!/usr/bin/env sh
  for svg in *.svg; do
    png="${svg%.svg}.png"
    if [ ! -e "$png" -o "$svg" -nt "$png" ]; then
      echo "$png"
      resvg "$svg" "$png"
    fi
  done

# NH_VERSION reaches the settings screen as a compiler flag, which make doesn't
# track, so settingsdialog.o is always rebuilt to keep the shown version current.

# Build the nickel QT plugin
[group('build')]
[working-directory('hook')]
build-hook:
  rm -f src/settings/settingsdialog.o
  make

# Build the rust CLI
[group('build')]
[working-directory('cli')]
build-cli:
  cargo build --release --target=arm-unknown-linux-gnueabihf

[group('build')]
build: build-res build-hook build-cli

# Package files into installable KoboRoot.tgz
[group('package')]
package:
  #!/usr/bin/env sh
  mkdir KoboRoot
  cd KoboRoot
  mkdir -p usr/local/Kobo/imageformats/ mnt/onboard/.adds/NickelStorygraph
  cp ../hook/libstorygraph.so                                                usr/local/Kobo/imageformats/
  cp ../cli/target/arm-unknown-linux-gnueabihf/release/nickel-storygraph-cli mnt/onboard/.adds/NickelStorygraph/cli
  cp ../hook/res/config_example.ini                                          mnt/onboard/.adds/NickelStorygraph
  tar -vczf ../KoboRoot.tgz . | grep '[^/]$'
  cd ..
  rm -r KoboRoot

# Build KoboRoot.tgz within NickelTC docker container
[group('package')]
build-package:
  docker run --volume="$PWD:$PWD" --workdir="$PWD" --volume="nickeltc-cargo-cache:/cargo/registry" --rm strayrose/nickeltc just build package

# Copy KoboRoot.tgz onto kobo device
[group('package')]
copy-package: build-package
  cp KoboRoot.tgz /media/$(whoami)/KOBOeReader/.kobo/
  sudo eject /media/$(whoami)/KOBOeReader/

# Format all source files
[group('helpers')]
format:
  cd cli && cargo fmt
  clang-format -i hook/src/**/*.cc hook/src/*.cc
  clang-format -i hook/src/**/*.h hook/src/*.h

[group('helpers')]
clean:
  cd hook && make clean
  find hook/src -name '*.d' -delete
  cd cli && cargo clean
  rm -fv KoboRoot.tgz
  for f in hook/res/*.png; do git ls-files --error-unmatch $f > /dev/null 2>&1 || rm -v $f; done

# Run `logread` over ssh
[group('helpers')]
logs:
  #!/usr/bin/env expect
  spawn ssh $::env(KOBO_SERVER)
  expect "password: "
  send "$::env(KOBO_PASSWORD)\r"
  expect -ex {[root@kobo ~]#}
  send "logread -f\r"
  interact
