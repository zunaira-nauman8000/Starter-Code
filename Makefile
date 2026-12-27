// Project Title: Rush Hour Taxi
// Student Name: Zunaira Nauman
// Roll Number: 260201087
// Course: Programming Fundamentals
// Section: A
# ============================================================
#  Makefile  –  Build Instructions for Rush Hour
#
#  How to use:
#    make          ->  compile the game (creates ./game)
#    make clean    ->  delete compiled files and start fresh
# ============================================================

# Compiler flags:
#   -g3   -> include debug information (useful for finding bugs)
#   -Wall -> show all compiler warnings
CXXFLAGS = -g3 -Wall -fmessage-length=0

# Object files produced by compiling each .cpp source file
OBJS = util.o game.o

# Libraries the game needs to link against:
#   -lglut  -> GLUT (window creation and input)
#   -lGLU   -> OpenGL Utility Library
#   -lGL    -> OpenGL (core graphics)
#   -lX11   -> X Window System (Linux display)
#   -lfreeimage -> image loading (for ReadImage)
#   -pthread    -> multi-threading support
LIBS = -L/usr/X11R6/lib -L/sw/lib -L/usr/sww/lib -L/usr/sww/bin \
       -L/usr/sww/pkg/Mesa/lib \
       -lglut -lGLU -lGL -lX11 -lfreeimage -pthread

# Name of the final executable
TARGET = game

# Default build target: compile object files, then link into ./game
$(TARGET): $(OBJS)
	$(CXX) -o $(TARGET) $(OBJS) $(LIBS)

all: $(TARGET)

# Remove compiled files so you can do a clean rebuild
clean:
	rm -f $(OBJS) $(TARGET)
