CFLAGS = -Wall -Wextra
LFLAGS =
LD     = `which clang`
TARGET = simple-daemon

all : $(TARGET)

$(TARGET) : $(TARGET).o
	$(LD) $^ -o $@ $(LFLAGS)

clean :
	$(RM) $(TARGET)
	$(RM) $(TARGET).o
	$(RM) *~

