windres app.rc app.o
g++ main.cpp app.o -o MineSweeper.exe -Os -s -static -municode -mwindows -lgdiplus -lole32
