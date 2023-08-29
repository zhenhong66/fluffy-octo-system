# debugegr -g -s
# debug log : -D PRINT_LOG  

CC = g++
CFLAGS = -D PRINT_LOG  
OBJS = main.o epd_device.o usb_controller.o tool.o

all: dpy_signage

dpy_signage:$(OBJS)
	$(CC) -O2 -o dpy_signage $^ \
	-lusb-1.0 libezxml.a

%.o:%.cpp
	$(CC) $(CFLAGS) -c -O2 -o $@ $<

clean:
	rm *.o
