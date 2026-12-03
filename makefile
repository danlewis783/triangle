# Microsoft NMAKE build. Prefer .\build.ps1 for pinned tools and isolated outputs.
# Direct use requires an x64 Native Tools command prompt; outputs go here.
CC = cl.exe
LD = link.exe
AR = lib.exe
CFLAGS = /nologo /TC /O2 /fp:strict /MT /DNO_TIMER /D_CRT_SECURE_NO_WARNINGS /Brepro /experimental:deterministic /pathmap:"$(MAKEDIR)=/triangle"
LDFLAGS = /nologo /MACHINE:X64 /INCREMENTAL:NO /Brepro

all: trilibrary shared msvc-dll.exe

trilibrary: triangle-static.lib

shared: triangle.dll

tests: test\test_triangle.exe test\golden_runner.exe test\predicate_oracle.exe test\contract_validator.exe test\phase_runner.exe

triangle.obj: triangle.c triangle.h
	$(CC) $(CFLAGS) /c /Fotriangle.obj triangle.c

triangle-static.lib: triangle.obj
	$(AR) /nologo /MACHINE:X64 /Brepro /OUT:triangle-static.lib triangle.obj

triangle.dll: triangle.obj triangle.def
	$(LD) $(LDFLAGS) /DLL /DEF:triangle.def /IMPLIB:triangle.lib /OUT:triangle.dll triangle.obj

msvc-dll.obj: test\msvc-dll.c triangle.h
	$(CC) $(CFLAGS) /c /I. /Fomsvc-dll.obj test\msvc-dll.c

msvc-dll.exe: msvc-dll.obj triangle.dll
	$(LD) $(LDFLAGS) /OUT:msvc-dll.exe msvc-dll.obj triangle.lib

test\test_triangle.obj: test\test_triangle.c triangle.h test\unity\unity.h test\unity\unity_internals.h
	$(CC) $(CFLAGS) /c /I. /Itest\unity /Fo$@ test\test_triangle.c

test\unity\unity.obj: test\unity\unity.c test\unity\unity.h test\unity\unity_internals.h
	$(CC) $(CFLAGS) /c /Fo$@ test\unity\unity.c

test\test_triangle.exe: test\test_triangle.obj test\unity\unity.obj triangle-static.lib
	$(LD) $(LDFLAGS) /OUT:$@ $**

test\scenarios.obj: test\scenarios.c test\scenarios.h triangle.h
	$(CC) $(CFLAGS) /c /I. /Fo$@ test\scenarios.c

test\golden_runner.obj: test\golden_runner.c test\scenarios.h triangle.h
	$(CC) $(CFLAGS) /c /I. /Fo$@ test\golden_runner.c

test\golden_runner.exe: test\golden_runner.obj test\scenarios.obj triangle-static.lib
	$(LD) $(LDFLAGS) /OUT:$@ $**

test\predicate_oracle.obj: test\predicate_oracle.c triangle.c triangle.h
	$(CC) $(CFLAGS) /c /I. /Fo$@ test\predicate_oracle.c

test\predicate_oracle.exe: test\predicate_oracle.obj
	$(LD) $(LDFLAGS) /OUT:$@ $**

test\contract_validator.obj: test\contract_validator.c test\scenarios.h triangle.c triangle.h
	$(CC) $(CFLAGS) /c /I. /Fo$@ test\contract_validator.c

test\contract_validator.exe: test\contract_validator.obj test\scenarios.obj
	$(LD) $(LDFLAGS) /OUT:$@ $**

test\phase_runner.obj: test\phase_runner.c test\scenarios.h triangle.h
	$(CC) $(CFLAGS) /c /I. /Fo$@ test\phase_runner.c

test\phase_runner.exe: test\phase_runner.obj test\scenarios.obj triangle-static.lib
	$(LD) $(LDFLAGS) /OUT:$@ $**

distclean:
	-del /Q triangle.obj triangle-static.lib triangle.dll triangle.lib triangle.exp msvc-dll.obj msvc-dll.exe
	-del /Q test\test_triangle.exe test\golden_runner.exe test\predicate_oracle.exe test\contract_validator.exe test\phase_runner.exe
	-del /Q test\test_triangle.obj test\golden_runner.obj test\predicate_oracle.obj test\contract_validator.obj test\phase_runner.obj test\scenarios.obj test\unity\unity.obj
