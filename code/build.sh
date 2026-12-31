#!/bin/sh
# Builds lastlimb.dol: with devkitPro from /opt/devkitpro if it is there, else in the official container.
if [ -x /opt/devkitpro/devkitPPC/bin/powerpc-eabi-g++ ]; then
	export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC; export PATH=$PATH:$DEVKITPPC/bin:$DEVKITPRO/tools/bin
	exec make -j${JOBS:-4} "$@"
fi
docker run --rm -v "$PWD":/w -w /w devkitpro/devkitppc sh -c 'export PATH=$PATH:$DEVKITPPC/bin:$DEVKITPRO/tools/bin; make -j${JOBS:-4} "$@"' sh "$@"
