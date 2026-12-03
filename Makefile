CC = gcc
TARGET = program
SRCS = main.c smm_object.c smm_database.c
HDRS = smm_common.h smm_object.h smm_database.h

$(TARGET): $(SRCS) $(HDRS)
	$(CC) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET) $(TARGET).exe