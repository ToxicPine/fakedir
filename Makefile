libfakedir.dylib: fakedir.o trivial_replacements.o execve.o
	$(CC) $(CFLAGS) -shared $^ -o $@

fakedir.o: fakedir.c common.h execve.h
trivial_replacements.o: trivial_replacements.c common.h
execve.o: execve.c common.h

.PHONY: check
check: libfakedir.dylib tests
	@dir=$$(mktemp -d); trap 'rm -rf "$$dir"' EXIT; \
	FAKEDIR_PATTERN=/fakedir-test FAKEDIR_TARGET="$$dir" \
	DYLD_INSERT_LIBRARIES="$(CURDIR)/libfakedir.dylib" ./tests /fakedir-test
