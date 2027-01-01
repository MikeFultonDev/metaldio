SRCDIR=src
DEPDIR=src/deps
BLDDIR=obj
ARDIR=../lib
SVCDIR=../../services/lib
BINDIR=bin
archive=libbpamiocore.a
svcarchive=libbpamiosvcs.a

csource := $(shell find $(SRCDIR) -type f -name *.c)
cobjs   := $(patsubst $(SRCDIR)/%,$(BLDDIR)/%,$(csource:.c=.o))
objects := $(cobjs)
cdeps   := $(patsubst $(SRCDIR)/%,$(DEPDIR)/%,$(csource:.c=.d))
pgms    := $(BINDIR)/basiccreate $(BINDIR)/basicread $(BINDIR)/basicrddir $(BINDIR)/basicalloc $(BINDIR)/basicenq $(BINDIR)/basicmem $(BINDIR)/basicddfreetest $(BINDIR)/basicleaktest
all: $(pgms)

clean:
	rm -rf $(objects) $(pgms) $(DEPDIR)

$(DEPDIR)/%.d: $(SRCDIR)/%.c
	mkdir -p $(DEPDIR) ; \
	rm -f $@; \
	clang -MM -MP $(CORE_CPPFLAGS) $< > $@;

include $(cdeps)

INCDIR=include

$(BINDIR)/basicrddir: $(BLDDIR)/basicrddir.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicread: $(BLDDIR)/basicread.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basiccreate: $(BLDDIR)/basiccreate.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicenq: $(BLDDIR)/basicenq.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicmem: $(BLDDIR)/basicmem.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicalloc: $(BLDDIR)/basicalloc.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicddfreetest: $(BLDDIR)/basicddfreetest.o $(ARDIR)/$(archive) $(SVCDIR)/$(svcarchive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BINDIR)/basicleaktest: $(BLDDIR)/basicleaktest.o $(SVCDIR)/$(svcarchive) $(ARDIR)/$(archive)
	mkdir -p $(BINDIR) ;
	$(LD) $(LDFLAGS) -o $@ $^ >$@.llst

$(BLDDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(BLDDIR) ;
	$(CC) $(CORE_CPPFLAGS) $(CFLAGS) -c -o $@ $<

.PHONY: all clean
