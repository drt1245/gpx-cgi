CXX=g++
PKGS=pugixml
CXXFLAGS=-std=gnu++20 -Wall -Wextra -Wno-psabi -O2 `pkg-config --cflags $(PKGS)`
LDFLAGS=`pkg-config --libs $(PKGS)` -lssl -lcrypto

gpx-cgi: gpx-cgi.cpp
	$(CXX) $(CXXFLAGS) gpx-cgi.cpp -o gpx-cgi $(LDFLAGS)

install: gpx-cgi
	install -m 755 gpx-cgi /usr/lib/cgi-bin/

clean:
	rm -f gpx-cgi
