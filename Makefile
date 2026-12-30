NT_API_PATH ?= ../distingNT_API

plugins/randi.o: randi.cpp
	mkdir -p $(@D)
	arm-none-eabi-c++ -std=c++11 -mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -fno-rtti -fno-exceptions -fno-math-errno -fno-tree-loop-distribute-patterns -Os -fPIC -Wall -I$(NT_API_PATH)/include -c -o $@ $<

clean:
	rm -rf plugins
