CFLAGS=-g -O2 -Wall -pedantic -DDEBUG
LDFLAGS=-g -O2
BININSTDIR=/home/xblast/bin
LOADLIBES=-lefence

TARGETS=pgmtoepm epmtopgm epmtoppm epmarrange pbmarrange epmhalf ppmtoepm \
	epmcompress epmuncompress epmcompress2

all: $(TARGETS)

install: all
	$(foreach prg,$(TARGETS),install -m 755 -c $(prg) $(BININSTDIR); )

clean:
	rm -f $(TARGETS) core *~ *.o

