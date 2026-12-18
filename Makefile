.PHONY: all clean test 
CC = gcc

TARGET = sed_simplified

FLAGS = -Wall -Wextra 

SOURCES = parser.c text_editor.c operations_with_text.c

OBJECTS = $(SOURCES:.c=.o)

HEADER = simple_sed.h

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) $(FLAGS) -o $(TARGET)

%.o: %.c $(HEADER)
	$(CC) $(FLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

test: $(TARGET)
	printf "id=12 x=3\n" > in.txt
	printf "id=N x=N\n" > exp.txt
	./$(TARGET) in.txt 's/[0-9]+/N/'
	diff in.txt exp.txt
	
	printf "INFO ok\nDEBUG err\n" > in.txt
	printf "INFO ok\n" > exp.txt
	./$(TARGET) in.txt '/^DEBUG/d'
	diff in.txt exp.txt
	rm -f in.txt exp.txt
