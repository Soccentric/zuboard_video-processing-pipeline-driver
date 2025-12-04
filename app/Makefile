# Makefile for the user-space application component of rpi_pwm_generator_using_gpio

CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LDFLAGS =
TARGET = rpi_pwm_generator_using_gpio_app
SOURCES = main.c
HEADERS = rpi_pwm_generator_using_gpio.h

OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean