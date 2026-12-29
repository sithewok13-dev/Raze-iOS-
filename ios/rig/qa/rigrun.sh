#!/bin/bash
# rigrun.sh <name> <script> [raze args...]: one Linux rig run (the QA pass),
# logs in $QA/run/<name>.out (the console, -stdout) and .log (the overlay's).
# env: QA=scratch folder (home-<G>/.config/raze/raze.ini there: the data's
# folder in [GameSearch.Directories], and in [GlobalSettings]
# queryiwad=false, vid_preferbackend=2, gl_es=true: the rig's GLES path;
# with Vulkan's default it falls back to desktop GL and draws black),
# G=its game (default rr), X=X display (default 79: one per parallel run),
# TMO=timeout s, BUILD (default /home/user/build/rig), ZMUSIC_LIB (its dir).
# stdbuf: the rig's quit is _exit, so the console lines are line-buffered.
S=${QA:-$HOME/qa}
n=$1; sc=$2; shift 2
X=${X:-79}; G=${G:-rr}
H=$S/home-$G-$X; [ -d $H ] || cp -r $S/home-$G $H
cd ${BUILD:-/home/user/build/rig}
pgrep -f "Xvfb :$X " >/dev/null || (Xvfb :$X -screen 0 2000x921x24 >/dev/null 2>&1 &) ; sleep 0.5
RIGDISPLAY=:$X LD_LIBRARY_PATH=${ZMUSIC_LIB:-/home/user/build/zmusic/build/source} DISPLAY=:$X HOME=$H TOUCHRIG_SCRIPT=$sc TOUCHRIG_LOG=$S/run/$n.log TOUCHRIG_DUMP=$S/run/$n.dump TOUCHRIG_SCREEN="956 440 62 21" timeout ${TMO:-300} stdbuf -oL -eL ./raze -stdout "$@" > $S/run/$n.out 2>&1
echo rc=$?
