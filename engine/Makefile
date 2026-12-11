DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT := $(abspath $(DIR)/..)

CXX = g++
AR = ar
LD = g++
WINDRES = windres

INC = -I$(ROOT)/dependencies/glm
CFLAGS = -Wall -std=c++20 -fPIC -m64 -fexceptions
RCFLAGS = 
RESINC = 
LIBDIR = 
LIB = -lglut -lGL -lGLU -lassimp -lfreeimage
LDFLAGS = -m64

INC_DEBUG = $(INC)
CFLAGS_DEBUG = $(CFLAGS) -g -D_DEBUG
RESINC_DEBUG = $(RESINC)
RCFLAGS_DEBUG = $(RCFLAGS)
LIBDIR_DEBUG = $(LIBDIR)
LIB_DEBUG = $(LIB)
LDFLAGS_DEBUG = $(LDFLAGS)
OBJDIR_DEBUG = $(DIR)/obj/Debug
DEP_DEBUG = 
OUT_DEBUG = $(DIR)/bin/Debug/libengine.so

INC_RELEASE = $(INC)
CFLAGS_RELEASE = $(CFLAGS) -O2 -DNDEBUG
RESINC_RELEASE = $(RESINC)
RCFLAGS_RELEASE = $(RCFLAGS)
LIBDIR_RELEASE = $(LIBDIR)
LIB_RELEASE = $(LIB)
LDFLAGS_RELEASE = $(LDFLAGS) -s
OBJDIR_RELEASE = $(DIR)/obj/Release
DEP_RELEASE = 
OUT_RELEASE = $(DIR)/bin/Release/libengine.so

OBJ_DEBUG = $(OBJDIR_DEBUG)/engine.o $(OBJDIR_DEBUG)/object.o $(OBJDIR_DEBUG)/node.o $(OBJDIR_DEBUG)/material.o $(OBJDIR_DEBUG)/texture.o $(OBJDIR_DEBUG)/mesh.o $(OBJDIR_DEBUG)/light.o $(OBJDIR_DEBUG)/camera.o $(OBJDIR_DEBUG)/list.o

OBJ_RELEASE = $(OBJDIR_RELEASE)/engine.o $(OBJDIR_RELEASE)/object.o $(OBJDIR_RELEASE)/node.o $(OBJDIR_RELEASE)/material.o $(OBJDIR_RELEASE)/texture.o $(OBJDIR_RELEASE)/mesh.o $(OBJDIR_RELEASE)/light.o $(OBJDIR_RELEASE)/camera.o $(OBJDIR_RELEASE)/list.o

all: debug release

clean: clean_debug clean_release

before_debug: 
	test -d $(DIR)/bin/Debug || mkdir -p $(DIR)/bin/Debug
	test -d $(OBJDIR_DEBUG) || mkdir -p $(OBJDIR_DEBUG)

after_debug: 

debug: before_debug out_debug after_debug

out_debug: before_debug $(OBJ_DEBUG) $(DEP_DEBUG)
	$(LD) -shared $(LIBDIR_DEBUG) $(OBJ_DEBUG)  -o $(OUT_DEBUG) $(LDFLAGS_DEBUG) $(LIB_DEBUG)

$(OBJDIR_DEBUG)/engine.o: $(DIR)/engine.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/engine.cpp -o $(OBJDIR_DEBUG)/engine.o

$(OBJDIR_DEBUG)/object.o: $(DIR)/object.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/object.cpp -o $(OBJDIR_DEBUG)/object.o

$(OBJDIR_DEBUG)/node.o: $(DIR)/node.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/node.cpp -o $(OBJDIR_DEBUG)/node.o

$(OBJDIR_DEBUG)/material.o: $(DIR)/material.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/material.cpp -o $(OBJDIR_DEBUG)/material.o

$(OBJDIR_DEBUG)/texture.o: $(DIR)/texture.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/texture.cpp -o $(OBJDIR_DEBUG)/texture.o

$(OBJDIR_DEBUG)/mesh.o: $(DIR)/mesh.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/mesh.cpp -o $(OBJDIR_DEBUG)/mesh.o

$(OBJDIR_DEBUG)/light.o: $(DIR)/light.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/light.cpp -o $(OBJDIR_DEBUG)/light.o

$(OBJDIR_DEBUG)/camera.o: $(DIR)/camera.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/camera.cpp -o $(OBJDIR_DEBUG)/camera.o

$(OBJDIR_DEBUG)/list.o: $(DIR)/list.cpp
	$(CXX) $(CFLAGS_DEBUG) $(INC_DEBUG) -c $(DIR)/list.cpp -o $(OBJDIR_DEBUG)/list.o

clean_debug: 
	rm -f $(OBJ_DEBUG) $(OUT_DEBUG)
	rm -rf $(DIR)/bin/Debug
	rm -rf $(OBJDIR_DEBUG)

before_release: 
	test -d $(DIR)/bin/Release || mkdir -p $(DIR)/bin/Release
	test -d $(OBJDIR_RELEASE) || mkdir -p $(OBJDIR_RELEASE)

after_release: 

release: before_release out_release after_release

out_release: before_release $(OBJ_RELEASE) $(DEP_RELEASE)
	$(LD) -shared $(LIBDIR_RELEASE) $(OBJ_RELEASE)  -o $(OUT_RELEASE) $(LDFLAGS_RELEASE) $(LIB_RELEASE)

$(OBJDIR_RELEASE)/engine.o: $(DIR)/engine.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/engine.cpp -o $(OBJDIR_RELEASE)/engine.o

$(OBJDIR_RELEASE)/object.o: $(DIR)/object.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/object.cpp -o $(OBJDIR_RELEASE)/object.o

$(OBJDIR_RELEASE)/node.o: $(DIR)/node.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/node.cpp -o $(OBJDIR_RELEASE)/node.o

$(OBJDIR_RELEASE)/material.o: $(DIR)/material.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/material.cpp -o $(OBJDIR_RELEASE)/material.o

$(OBJDIR_RELEASE)/texture.o: $(DIR)/texture.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/texture.cpp -o $(OBJDIR_RELEASE)/texture.o

$(OBJDIR_RELEASE)/mesh.o: $(DIR)/mesh.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/mesh.cpp -o $(OBJDIR_RELEASE)/mesh.o

$(OBJDIR_RELEASE)/light.o: $(DIR)/light.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/light.cpp -o $(OBJDIR_RELEASE)/light.o

$(OBJDIR_RELEASE)/camera.o: $(DIR)/camera.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/camera.cpp -o $(OBJDIR_RELEASE)/camera.o

$(OBJDIR_RELEASE)/list.o: $(DIR)/list.cpp
	$(CXX) $(CFLAGS_RELEASE) $(INC_RELEASE) -c $(DIR)/list.cpp -o $(OBJDIR_RELEASE)/list.o

clean_release: 
	rm -f $(OBJ_RELEASE) $(OUT_RELEASE)
	rm -rf $(DIR)/bin/Release
	rm -rf $(OBJDIR_RELEASE)

.PHONY: before_debug after_debug clean_debug before_release after_release clean_release
