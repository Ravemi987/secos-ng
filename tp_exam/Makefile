#!/usr/bin/make -f

include ../utils/config.mk
objects += tp.o paging.o gdt.o syscall.o task.o user.o utils.o irq.o

TEST_DEFS ?=
ifneq ($(strip $(ENABLE_TESTS)$(TEST_DEFS)),)
objects += tests.o
CFLAGS += -DENABLE_TESTS $(TEST_DEFS)
endif

include ../utils/rules.mk
#-include $(dependencies)

