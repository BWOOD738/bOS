#!/usr/bin/env bash

set -euo pipefail

BINUTILS_VERSION=2.47
BINUTILS_SHA256=6b65d318b49c3b59c329ba712c3f4f0b0282269ce6dc5a2038a100aaf309059f
GCC_VERSION=16.2.0
GCC_SHA256=e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e

TARGET=x86_64-elf
PREFIX="${PREFIX:-$HOME/opt/cross}"
TOOLCHAIN_BUILD_DIR="${TOOLCHAIN_BUILD_DIR:-$HOME/toolchain-build}"
GNU_MIRROR="${GNU_MIRROR:-https://ftpmirror.gnu.org}"
KEEP_BUILD="${KEEP_BUILD:-0}"

APT_PACKAGES=(
    # Needed to build the cross compiler (OSDev wiki)
    build-essential bison flex libgmp3-dev libmpc-dev libmpfr-dev texinfo libisl-dev
    # Needed to download and unpack the sources
    ca-certificates curl xz-utils zstd
    # Needed by the bOS Makefile: assemble, fetch Limine, make the ISO
    nasm git xorriso
    # make run / make debug / make analyze
    qemu-system-x86 qemu-system-gui gdb clang-tools
)

log()  { printf '\n\033[1;32m==>\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33mwarning:\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31merror:\033[0m %s\n' "$*" >&2; exit 1; }

check_environment() {
    if [[ $EUID -eq 0 && -n ${SUDO_USER:-} && $SUDO_USER != root ]]; then
        die "don't run this with sudo; the toolchain would end up in root's home directory"
    fi
    [[ $(uname -m) == x86_64 ]] || die "this script expects an x86_64 host (found $(uname -m))"

    local distro
    distro=$(. /etc/os-release && echo "${ID:-unknown} ${VERSION_ID:-unknown}")
    [[ $distro == "ubuntu 24.04" ]] || warn "written for Ubuntu 24.04, found: $distro"

    # The GNU build systems break on paths containing whitespace.
    [[ "$PREFIX$TOOLCHAIN_BUILD_DIR" != *[[:space:]]* ]] || die "PREFIX and TOOLCHAIN_BUILD_DIR must not contain spaces"
    [[ $PREFIX == /* && $TOOLCHAIN_BUILD_DIR == /* ]] || die "PREFIX and TOOLCHAIN_BUILD_DIR must be absolute paths"

    if [[ -z ${JOBS:-} ]]; then
        # Allow about 1 GiB of RAM per job so the GCC build isn't killed for lack of memory.
        local cpus mem_gib
        cpus=$(nproc)
        mem_gib=$(awk '/^MemTotal:/ { print int($2 / 1048576) }' /proc/meminfo)
        JOBS=$(( cpus < mem_gib ? cpus : mem_gib ))
        (( JOBS >= 1 )) || JOBS=1
    fi
}

install_packages() {
    local sudo=()
    [[ $EUID -eq 0 ]] || sudo=(sudo)

    log "Installing Ubuntu packages"
    "${sudo[@]}" apt-get update
    "${sudo[@]}" env DEBIAN_FRONTEND=noninteractive apt-get install -y "${APT_PACKAGES[@]}"
}

# fetch <path below the GNU mirror> <sha256>
fetch() {
    local path=$1 sha=$2
    local file="$TOOLCHAIN_BUILD_DIR/${path##*/}"

    if [[ -f $file ]] && echo "$sha  $file" | sha256sum --check --status; then
        log "Already downloaded: ${file##*/}"
        return
    fi

    log "Downloading ${file##*/}"
    curl --fail --location --retry 3 --progress-bar -o "$file.part" "$GNU_MIRROR/$path" ||
        curl --fail --location --retry 3 --progress-bar -o "$file.part" "https://ftp.gnu.org/gnu/$path" ||
        die "could not download $path"
    echo "$sha  $file.part" | sha256sum --check --status ||
        die "checksum mismatch for ${file##*/}; not using it"
    mv "$file.part" "$file"
}

binutils_installed() {
    local ld="$PREFIX/bin/$TARGET-ld"
    [[ -x $ld ]] || return 1
    # Release builds can report a date suffix, e.g. 2.47.20260726.
    local found
    found=$("$ld" --version | awk 'NR == 1 { print $NF }')
    [[ $found =~ ^${BINUTILS_VERSION//./\\.}(\.[0-9]{8})?$ ]]
}

gcc_installed() {
    local gcc="$PREFIX/bin/$TARGET-gcc" libgcc libstdcxx
    [[ -x $gcc ]] || return 1
    [[ $("$gcc" -dumpfullversion) == "$GCC_VERSION" ]] || return 1
    libgcc=$("$gcc" -mno-red-zone -print-libgcc-file-name)
    libstdcxx=$("$gcc" -mno-red-zone -print-file-name=libstdc++.a)
    [[ $libgcc == */no-red-zone/libgcc.a && -f $libgcc && $libstdcxx == /* && -f $libstdcxx ]]
}

build_binutils() {
    if binutils_installed; then
        log "binutils $BINUTILS_VERSION already installed, skipping"
        return
    fi

    fetch "binutils/binutils-$BINUTILS_VERSION.tar.zst" "$BINUTILS_SHA256"

    local src="$TOOLCHAIN_BUILD_DIR/binutils-$BINUTILS_VERSION" build="$TOOLCHAIN_BUILD_DIR/build-binutils"
    rm -rf "$src" "$build"
    log "Unpacking binutils"
    tar -xf "$src.tar.zst" -C "$TOOLCHAIN_BUILD_DIR"
    mkdir "$build"

    log "Building binutils $BINUTILS_VERSION"
    pushd "$build" >/dev/null
    "$src/configure" \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --with-sysroot \
        --disable-nls \
        --disable-werror \
        --enable-default-execstack=no
    make -j"$JOBS"
    make install
    popd >/dev/null

    [[ $KEEP_BUILD == 1 ]] || rm -rf "$src" "$build"
}

# The kernel is compiled with -mno-red-zone, so libgcc needs a matching variant.
add_no_red_zone_multilib() {
    local src=$1

    printf '%s\n' \
        '# Add libgcc multilib variant without red-zone requirement' \
        'MULTILIB_OPTIONS += mno-red-zone' \
        'MULTILIB_DIRNAMES += no-red-zone' \
        >"$src/gcc/config/i386/t-x86_64-elf"

    sed -i '/^x86_64-\*-elf\*)$/a\	tmake_file="${tmake_file} i386/t-x86_64-elf"' "$src/gcc/config.gcc"
    grep -qF 'i386/t-x86_64-elf' "$src/gcc/config.gcc" ||
        die "could not patch gcc/config.gcc (has its layout changed?)"
}

build_gcc() {
    if gcc_installed; then
        log "GCC $GCC_VERSION already installed, skipping"
        return
    fi

    command -v "$TARGET-as" >/dev/null || die "$TARGET-as is not in PATH"
    fetch "gcc/gcc-$GCC_VERSION/gcc-$GCC_VERSION.tar.xz" "$GCC_SHA256"

    local src="$TOOLCHAIN_BUILD_DIR/gcc-$GCC_VERSION" build="$TOOLCHAIN_BUILD_DIR/build-gcc"
    rm -rf "$src" "$build"
    log "Unpacking GCC"
    tar -xf "$src.tar.xz" -C "$TOOLCHAIN_BUILD_DIR"
    add_no_red_zone_multilib "$src"
    mkdir "$build"

    log "Building GCC with $JOBS job(s). This is the slow part; expect it to take a while."
    pushd "$build" >/dev/null
    "$src/configure" \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --disable-nls \
        --enable-languages=c,c++ \
        --without-headers \
        --enable-initfini-array \
        --disable-hosted-libstdcxx
    make -j"$JOBS" all-gcc
    make -j"$JOBS" all-target-libgcc
    make -j"$JOBS" all-target-libstdc++-v3
    make install-gcc
    make install-target-libgcc
    make install-target-libstdc++-v3
    popd >/dev/null

    [[ $KEEP_BUILD == 1 ]] || rm -rf "$src" "$build"
}

add_to_path() {
    local marker="# x86_64-elf cross compiler (added by bOS install-deps.sh)"
    if ! grep -qF "$marker" "$HOME/.bashrc" 2>/dev/null; then
        log "Adding $PREFIX/bin to PATH in ~/.bashrc"
        printf '\n%s\nexport PATH="%s/bin:$PATH"\n' "$marker" "$PREFIX" >>"$HOME/.bashrc"
    fi
}

verify() {
    log "Checking the installation"

    local tool
    for tool in make gcc ld nasm git xorriso qemu-system-x86_64 gdb scan-build; do
        command -v "$tool" >/dev/null || die "$tool is missing"
    done
    gcc_installed || die "the cross compiler is incomplete"

    # Compile a freestanding file with the same key flags the bOS Makefile uses.
    printf '#include <stdarg.h>\n#include <stdatomic.h>\n#include <stdint.h>\nuint64_t answer(void) { return 42; }\n' |
        "$PREFIX/bin/$TARGET-gcc" -std=gnu23 -ffreestanding -mcmodel=large -mno-red-zone \
            -mgeneral-regs-only -x c -c - -o /dev/null ||
        die "the cross compiler could not compile a test file"

    "$PREFIX/bin/$TARGET-gcc" --version | head -n 1
    "$PREFIX/bin/$TARGET-ld" --version | head -n 1
    nasm -v
    echo "libgcc for the kernel: $("$PREFIX/bin/$TARGET-gcc" -mno-red-zone -print-libgcc-file-name)"
}

main() {
    check_environment
    install_packages

    mkdir -p "$PREFIX" "$TOOLCHAIN_BUILD_DIR"
    export PATH="$PREFIX/bin:$PATH"

    build_binutils
    build_gcc
    add_to_path
    verify

    log "Done. Open a new terminal (or run: source ~/.bashrc), then in the bOS directory: make run"
    if [[ $PREFIX != "$HOME/opt/cross" ]]; then
        warn "the bOS Makefile looks in \$HOME/opt/cross; build with: make run CC=$PREFIX/bin/$TARGET-gcc"
    fi
}

main "$@"