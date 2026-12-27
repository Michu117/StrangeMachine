#!/usr/bin/env bash
# Collect what builds the game from the player's disc: recompiler, compiler, linker, headers and our own
# code already compiled. Runs inside the container of the Containerfile, called by package.sh.
#
#   toolkit.sh BUILD SDK OUTPUT      BUILD: the finished CMake build, SDK: the released SDK package
#
# The output has no game code. It needs only the glibc of the player's system, 2.39 or newer.
set -euo pipefail
build=$1 sdk=$2 out=$3 gnu=x86_64-linux-gnu
rm -rf "$out"; mkdir -p "$out"/{bin,lib,ours,sysroot/usr/lib/gcc/$gnu,sysroot/usr/include/$gnu}
cp /usr/lib/llvm-20/bin/clang-20 "$out/bin/clang++"; cp /usr/lib/llvm-20/bin/lld "$out/bin/ld.lld"
cp "$sdk/bin/rexglue" "$out/bin/"; cp "$sdk"/bin/rexglue-* "$out/"
# Their libraries, except those of glibc, which must be the ones of the system.
ldd "$out"/bin/* | awk '$3 ~ /^\// {print $3}' | sort -u |
  grep -vE '/(libc|libm|libdl|libpthread|librt|libresolv)\.so' | xargs -I{} cp -L {} "$out/lib/"
strip --strip-unneeded "$out"/bin/* "$out"/lib/* 2>/dev/null || true
mkdir -p "$out/lib/clang/20"; cp -r /usr/lib/llvm-20/lib/clang/20/include "$out/lib/clang/20/"
# Headers and start files.
root=$out/sysroot/usr
for d in asm asm-generic bits gnu sys; do cp -rL /usr/include/$gnu/$d "$root/include/$gnu/" 2>/dev/null || true; done
cp -L /usr/include/*.h "$root/include/"; cp -L /usr/include/$gnu/*.h "$root/include/$gnu/" 2>/dev/null || true
for d in linux asm-generic arpa net netinet rpc; do cp -rL /usr/include/$d "$root/include/" 2>/dev/null || true; done
mkdir -p "$root/include/c++" "$root/include/$gnu/c++"
cp -r /usr/include/c++/13 "$root/include/c++/"; cp -r /usr/include/$gnu/c++/13 "$root/include/$gnu/c++/"
mkdir -p "$root/lib/$gnu" "$root/lib/gcc/$gnu/13" "$out/sysroot/lib/$gnu" "$out/sysroot/lib64"
cp -L /usr/lib/$gnu/{crt1.o,Scrt1.o,crti.o,crtn.o,libc.so,libc_nonshared.a,libm.so,libdl.a,libpthread.a} "$root/lib/$gnu/"
cp -L /lib/$gnu/{libc.so.6,libm.so.6,libmvec.so.1,libgcc_s.so.1} "$out/sysroot/lib/$gnu/"
cp -L /lib64/ld-linux-x86-64.so.2 "$out/sysroot/lib64/"
cp -L /usr/lib/gcc/$gnu/13/{crtbegin.o,crtbeginS.o,crtend.o,crtendS.o,libgcc.a,libgcc_s.so,libstdc++.so} "$root/lib/gcc/$gnu/13/"
# The licence of every package a copied file comes from.
mkdir -p "$out/licenses"
for p in $({ dpkg -S /usr/lib/llvm-20/bin/clang-20 /usr/lib/llvm-20/bin/lld /usr/include/c++/13 /usr/include/linux \
      /usr/include/stdio.h /usr/lib/$gnu/crt1.o /usr/lib/gcc/$gnu/13/libgcc.a /usr/lib/llvm-20/lib/clang/20/include
    ldd /usr/lib/llvm-20/bin/{clang-20,lld} | awk '$3 ~ /^\// {print $3}' | sort -u |
      while read -r f; do dpkg -S "$f" 2>/dev/null || dpkg -S "$(realpath "$f")" 2>/dev/null || dpkg -S "/usr$f"; done
  } | sed 's/: .*//; s/:amd64//g; s/, /\n/g' | sort -u); do cp -L "/usr/share/doc/$p/copyright" "$out/licenses/$p.txt"; done
# The SDK and our code. Nothing below comes from the disc.
cp -r "$sdk/include" "$out/include"; cp "$sdk/lib/librexxenos.a" "$out/ours/"
find "$build/CMakeFiles/condemned_common.dir/Release" "$build/CMakeFiles/condemned.dir/Release" -name '*.o' |
  while read -r o; do cp "$o" "$out/ours/$(basename "$o")"; done
rm -f "$out/ours/setup_stub.cpp.o"
if ls "$out"/ours | grep -q recomp; then echo "toolkit.sh: generated code in the toolkit" >&2; exit 1; fi
cp condemned_manifest.toml tools/package/build-game.sh "$out/"; cp -r src "$out/src"  # The recompiler reads which functions we replace.
# What the finished game depends on. The start script compares it to know if the game must be made again.
(cd "$out" && find ours src include bin condemned_manifest.toml build-game.sh -type f | LC_ALL=C sort |
  xargs sha256sum | sha256sum | cut -c1-32) >"$out/version"
