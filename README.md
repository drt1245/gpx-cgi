# GPX-CGI
## About
GPX-CGI is a CGI handler for .gpx files (GPS recordings). It generates HTML/CSS/JavaScript that displays the GPS data on a Leaflet map.
## Installation
```shell
sudo apt-get install libpugixml-dev libjs-leaflet libjs-chart.js
cd gpx-cgi
make
sudo make install
```
## lighttpd configuration
```
server.modules += ( "mod_cgi" )
cgi.assign = (
	".gpx" => "/usr/lib/cgi-bin/gpx-cgi"
)
```
## apache configuration
```
AddHandler gpx-file .gpx
Action gpx-file "/cgi-bin/gpx-cgi"
```
## License
MIT
