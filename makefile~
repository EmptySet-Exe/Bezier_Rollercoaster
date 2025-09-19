# This is pretty much a glorified bash/batch script
CC= g++

FILE= ./src/main.cpp ./include/common/shader.cpp

IP= -I./include

LP= -L./lib

LF= -lglu32 -lglew32s -lglfw3 -lopengl32 -lgdi32 -lAntTweakBar64

DF= -Wall -Wextra -pedantic -Og

RF= -O3

debug:
	$(CC) $(FILE) $(IP) $(LP) $(LF) $(DF) -o ./bin/p1_c

release:
	$(LC) $(FILE) $(IP) $(LP) $(LF) $(RF) -o ./bin/window_release

run_d:
	.\bin\window_debug

run_r:
	.\bin\window_releasese

clean:
	del .\bin\*.exe
