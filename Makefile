# ---- Kea RTOS — Build System ----
# Cross-compiles for RISC-V, runs on QEMU virt.
# If this Makefile scares you, the code will terrify you. Jokes!

CC      = riscv64-unknown-elf-gcc
AS      = riscv64-unknown-elf-gcc
LD      = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
OBJDUMP = riscv64-unknown-elf-objdump
QEMU    = qemu-system-riscv64

# ---- Maximum Pain ----
CFLAGS  = -std=c99 -ffreestanding -nostdlib \
          -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany \
          -Wall -Werror -Wextra -Wconversion -Wshadow \
          -Wstrict-prototypes -Wmissing-prototypes \
          -Wold-style-definition \
          -pedantic -O2 \
          -I src

ASFLAGS = -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany
LDFLAGS = -T link.ld -nostdlib -static

# ---- Sources ----
C_SRC   = src/main.c src/uart.c src/trap.c src/timer.c src/task.c src/sync.c
S_SRC   = src/startup.s src/trapent.s
C_OBJ   = $(C_SRC:.c=.o)
S_OBJ   = $(S_SRC:.s=.o)
OBJ     = $(S_OBJ) $(C_OBJ)
TARGET  = kea.elf

# ---- Rules ----
all: $(TARGET)

$(TARGET): $(OBJ) link.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

src/%.o: src/%.s
	$(AS) $(ASFLAGS) -c -o $@ $<

run: $(TARGET)
	$(QEMU) -machine virt -bios none -kernel $(TARGET) \
		-serial mon:stdio -nographic

disasm: $(TARGET)
	$(OBJDUMP) -d $(TARGET) | head -100

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all run disasm clean
