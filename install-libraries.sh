#!/bin/bash
# ============================================================
#  install-libraries.sh
#
#  Run this script ONCE before building the game for the first
#  time.  It installs all the required system libraries.
#
#  Usage:
#    bash install-libraries.sh
#
#  Libraries installed:
#    make          -> the build tool used by the Makefile
#    freeglut3-dev -> window creation and keyboard/mouse input
#    glew-utils / libglew-dev -> OpenGL extension loading
#    libfreeimage-dev -> image loading (PNG, JPG, etc.)
# ============================================================

sudo apt-get install make freeglut3-dev glew-utils libglew-dev libfreeimage-dev
