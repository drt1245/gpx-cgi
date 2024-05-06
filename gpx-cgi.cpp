//Copyright 2022, Damon Tarry
//SPDX-License-Identifier: 0BSD

#include <iostream>
#include <algorithm>
#include <limits>
#include <array>
#include <vector>
#include <map>
#include <iomanip>
#include <format>
#include <sstream>
#include <pugixml.hpp>
#include <date/date.h>
#include <string.h>
#include <math.h>
#include <filesystem>

#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "httplib.h"

static std::string escape_quote(std::string s)
{
	for(auto it = s.begin(); it != s.end(); ++it)
	{
		if(*it == '\'' || *it == '\\')
		{
			it = s.insert(it, '\\') + 1;
		}
		else if(*it == '\n' || *it == '\r')
		{
			it = s.insert(it, {'<', 'b', 'r'}) + 3;
			*it = '>';
		}
	}
	return s;
}

static std::string tolower(std::string s)
{
	for(char &c : s)
	{
		if(c == ' ')
		{
			c = '-';
		}
		else
		{
			c = tolower(c);
		}
	}
	return s;
}

static double lat_lon_dist(const double lat1, const double lon1, const double lat2, const double lon2)
{
	const double d_lat = (lat2 - lat1)*M_PI/180.0;
	const double d_lon = (lon2 - lon1)*M_PI/180.0;
	const double a = pow(sin(d_lat/2.0), 2.0) + cos(lat1*M_PI/180.0)*cos(lat2*M_PI/180.0)*pow(sin(d_lon/2.0),2.0);
	const double c = 2*atan2(sqrt(a), sqrt(1-a));
	return 3958.8*c; //miles
}

struct format_links
{
	const pugi::xml_node &parent;
	const std::string &parent_name;
};

static std::ostream& operator<<(std::ostream &os, const format_links &fm)
{
	for(const pugi::xml_node &link : fm.parent.children("link"))
	{
		if(const char * const href = link.attribute("href").value(); href)
		{
			os << "<br><a href=\"" << href << "\">" << (link.child("text") ? link.child_value("text") : fm.parent_name) << "</a>";
		}
	}
	return os;
}

//get QUERY_STRING environment variable and parse into map
static std::map<std::string, std::string> cgi_query_string()
{
	std::map<std::string, std::string> retval;
	//TODO: this is a naive parsing of the QUERY_STRING, and does not handle escaping or anything like that
	//NOTE: this is not thread safe, since it operates on the value returned by getenv()
	char * query_string = getenv("QUERY_STRING");
	if(!query_string)
	{
		return retval;
	}
	for(query_string = strtok(query_string, "&"); query_string != nullptr; query_string = strtok(nullptr, "&"))
	{
		char * separator = query_string;
		while(*separator != '=' && *separator != '\0')
		{
			++separator;
		}
		if(*separator == '\0')
		{
			retval[query_string] = "";
		}
		else
		{
			*separator = '\0';
			retval[query_string] = separator + 1;
			std::cerr << query_string << " = " << separator + 1 << std::endl;
		}
	}
	return retval;
}

int main(int argc, char **argv)
{
	const auto query_string = cgi_query_string();
	pugi::xml_document doc;
	if(argc != 2)
	{
		std::cout << "No GPX file specified\n";
		return 1;
	}
	if(pugi::xml_parse_result parse_result = doc.load_file(argv[1]); !parse_result)
	{
		std::cout << "error loading GPX file: " << parse_result.description() << '\n';
		return 1;
	}
	const pugi::xml_node &gpx = doc.child("gpx");
	const pugi::xml_node &metadata = gpx.child("metadata");
	const char * const filename = strrchr(argv[1], '/');
	const char * const title = metadata && metadata.child("name") ? metadata.child_value("name") : filename ? filename + 1 : argv[1];
	std::cout << std::fixed << std::setprecision(7)
	          << "Content-type:text/html\n\n"
	             "<!DOCTYPE html>\n"
	             "<html>\n"
	             "<head>\n"
	             "\t<meta charset='utf-8'>\n"
	             "\t<meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no' />\n"
	             "\t<title>" << title << "</title>\n"
	             "\t<link rel='icon' href=\"data:image/svg+xml,%3C%3Fxml version='1.0' encoding='iso-8859-1'%3F%3E%3C!DOCTYPE svg PUBLIC '-//W3C//DTD SVG 1.1//EN' 'http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd'%3E%3Csvg version='1.1' id='Capa_1' xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' x='0px' y='0px' viewBox='0 0 474.33 474.33' style='enable-background:new 0 0 474.33 474.33;' xml:space='preserve'%3E%3Cpath d='M466.83,96.539H291.64L189.221,26.838c-0.001-0.001-0.003-0.001-0.004-0.002c-0.281-0.191-0.579-0.358-0.885-0.51 c-0.057-0.028-0.114-0.056-0.171-0.082c-0.604-0.281-1.249-0.483-1.927-0.595c-0.074-0.012-0.148-0.024-0.223-0.034 c-0.331-0.045-0.666-0.076-1.01-0.076H7.5c-4.143,0-7.5,3.358-7.5,7.5v337.253c0,4.142,3.357,7.5,7.5,7.5h175.191l102.418,69.701 c1.244,0.847,2.715,1.3,4.22,1.3H466.83c4.143,0,7.5-3.358,7.5-7.5V104.039C474.33,99.897,470.973,96.539,466.83,96.539z M459.33,433.792H291.639l-102.418-69.701c-1.244-0.847-2.715-1.3-4.22-1.3H15V40.538h162.501v258.752c0,4.142,3.357,7.5,7.5,7.5 s7.5-3.358,7.5-7.5V47.215l89.097,60.635v262.442c0,4.142,3.357,7.5,7.5,7.5s7.5-3.358,7.5-7.5V111.539H459.33V433.792z M95.776,104.039c-19.606,0-35.5,15.894-35.5,35.5c0,19.606,27.734,88.751,35.5,88.751c7.256,0,35.5-69.145,35.5-88.751 C131.277,119.933,115.383,104.039,95.776,104.039z M95.776,159.3c-10.914,0-19.761-8.847-19.761-19.761 c0-10.913,8.847-19.761,19.761-19.761s19.761,8.847,19.761,19.761C115.537,150.453,106.69,159.3,95.776,159.3z'/%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3Cg%3E%3C/g%3E%3C/svg%3E%0A\" type='image/svg+xml' />\n"
	             "\t<link rel='stylesheet' href='/javascript/leaflet/leaflet.css'>\n"
	             "\t<script src='/javascript/leaflet/leaflet.min.js'></script>\n"
	             "\t<script src='/javascript/chart.js/Chart.min.js'></script>\n"
	             "\t<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/5.9.0/css/all.min.css'>\n"
	             "\t<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/leaflet-extra-markers/1.2.1/css/leaflet.extra-markers.min.css'>\n"
	             "\t<script src='https://cdnjs.cloudflare.com/ajax/libs/leaflet-extra-markers/1.2.1/js/leaflet.extra-markers.min.js'></script>\n"
	             "\t<style>\n"
	             "\t\t#map {height: calc(100vh - 16px);}\n"
	             "\t</style>\n"
	             "</head>\n"
	             "<body id='map'>\n"
	             "\t<script>\n"
	             "\t\tlet map = L.map('map');\n"
	             "\t\tL.control.scale().addTo(map);\n"
	             "\t\tlet tiles = {\n"
	             "\t\t\t'OpenStreetMap': L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {maxZoom: 18, attribution: 'Map data &copy; <a href=\"https://openstreetmap.org/copyright\">OpenStreetMap contributors</a>'}).addTo(map),\n"
	             "\t\t\t'OpenTopoMap': L.tileLayer('https://{s}.tile.opentopomap.org/{z}/{x}/{y}.png', {maxZoom: 16, attribution: 'Map data &copy; <a href=\"https://openstreetmap.org/copyright\">OpenStreetMap contributors</a> | Map style: &copy; <a href=\"https://opentopomap.org\">OpenTopoMap</a>'}),\n"
	             "\t\t\t'TopoOSM': L.layerGroup([\n"
	             "\t\t\t\tL.tileLayer('http://{s}.tile.stamen.com/toposm-color-relief/{z}/{x}/{y}.jpg', {maxZoom: 15}),\n"
	             "\t\t\t\tL.tileLayer('http://{s}.tile.stamen.com/toposm-contours/{z}/{x}/{y}.png', {maxZoom: 15}),\n"
	             "\t\t\t\tL.tileLayer('http://{s}.tile.stamen.com/toposm-features/{z}/{x}/{y}.png', {maxZoom: 15}),\n"
	             "\t\t\t], {maxZoom: 15, attribution: 'TopOSM by Lars Ahlzen &bull; Map data &copy; <a href=\"http://openstreetmap.org\">OpenStreetMap</a> contributors, <a href=\"http://creativecommons.org/licenses/by-sa/2.0/\">CC-BY-SA</a> and <a href=\"http://usgs.gov\">USGS</a>. Generously hosted by <a href=\"http://stamen.com\">Stamen</a>'}),\n"
	             "\t\t\t'CyclOSM': L.tileLayer('https://{s}.tile-cyclosm.openstreetmap.fr/cyclosm/{z}/{x}/{y}.png', {maxZoom: 18, attribution: 'Map data <a href=\"https://www.cyclosm.org\">CyclOSM</a> by &copy; <a href=\"https://openstreetmap.org/copyright\">OpenStreetMap contributors</a>'}),\n"
	             "\t\t\t'Esri Topo': L.tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Topo_Map/MapServer/tile/{z}/{y}/{x}', {maxZoom: 17, attribution: 'Tiles &copy; Esri &mdash; Esri, DeLorme, NAVTEQ, TomTom, Intermap, iPC, USGS, FAO, NPS, NRCAN, GeoBase, Kadaster NL, Ordnance Survey, Esri Japan, METI, Esri China (Hong Kong), and the GIS User Community'}),\n"
	             "\t\t\t'Esri Imagery': L.tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/{z}/{y}/{x}', {maxZoom: 17, attribution: 'Tiles &copy; Esri &mdash; Source: Esri, i-cubed, USDA, USGS, AEX, GeoEye, Getmapping, Aerogrid, IGN, IGP, UPR-EGP, and the GIS User Community'}),\n"
	             "\t\t\t'USGS Topo': L.tileLayer('https://basemap.nationalmap.gov/arcgis/rest/services/USGSTopo/MapServer/tile/{z}/{y}/{x}', {maxZoom: 16, attribution: 'Tiles courtesy of the <a href=\"https://usgs.gov/\">U.S. Geological Survey</a>'}),\n"
	             "\t\t\t'USGS Imagery': L.tileLayer('https://basemap.nationalmap.gov/arcgis/rest/services/USGSImageryTopo/MapServer/tile/{z}/{y}/{x}', {maxZoom: 16, attribution: 'Tiles courtesy of the <a href=\"https://usgs.gov/\">U.S. Geological Survey</a>'}),\n"
	             "\t\t};\n";
	double min_lat = std::numeric_limits<double>::max(),
	       max_lat = std::numeric_limits<double>::lowest(),
	       min_lon = std::numeric_limits<double>::max(),
	       max_lon = std::numeric_limits<double>::lowest();
	std::cout << "\t\tlet overlays = {\n"
	             "\t\t\t'OpenSnowMap': L.tileLayer('https://tiles.opensnowmap.org/pistes/{z}/{x}/{y}.png', {minZoom: 9, maxZoom: 18, attribution: 'Ski tiles courtesy of <a href=\"https://opensnowmap.org/\">OpenSnowMap</a>'}),\n";
	if(gpx.child("wpt"))
	{
		std::cout << "\t\t\t'Waypoints': L.layerGroup([\n";
		for(const pugi::xml_node &wpt : gpx.children("wpt"))
		{
			const double lat = wpt.attribute("lat").as_double();
			const double lon = wpt.attribute("lon").as_double();
			const std::string wpt_name = wpt.child("name") ? escape_quote(wpt.child_value("name")) : std::string{"unnamed waypoint"};
			const std::string wpt_desc = wpt.child("desc") ? std::string{"<br>"} + escape_quote(wpt.child_value("desc")) : std::string{};
			const std::string wpt_sym = wpt.child("sym") ? std::string{", {icon: L.ExtraMarkers.icon({icon: 'fa-"} + tolower(wpt.child_value("sym")) + "', prefix: 'fa', markerColor: 'blue'})}" : std::string{};
			std::cout << "\t\t\t\tL.marker([" << lat << ',' << lon << "]" << wpt_sym << ").bindPopup('<b>" << wpt_name << "</b>" << format_links{wpt, wpt_name} << wpt_desc << "'),\n";
			min_lat = std::min(min_lat, lat);
			max_lat = std::max(max_lat, lat);
			min_lon = std::min(min_lon, lon);
			max_lon = std::max(max_lon, lon);
		}
		if(const auto it = query_string.find("inreach"); it != query_string.end() && !it->second.empty())
		{
			httplib::Client hc{"https://share.garmin.com"};
			auto response = hc.Get(std::format("/Feed/Share/{}", it->second));
			pugi::xml_document inreach_xml;
			if(inreach_xml.load_string(response->body.c_str()))
			{
				const pugi::xml_node &kml = inreach_xml.child("kml");
				const pugi::xml_node &kml_doc = kml.child("Document");
				const pugi::xml_node &folder = kml_doc.child("Folder");
				const pugi::xml_node &placemark = folder.child("Placemark");
				const pugi::xml_node &extended_data = placemark.child("ExtendedData");
				std::optional<double> inreach_lat, inreach_lon;
				std::string inreach_time;
				for(const pugi::xml_node &data : extended_data.children("Data"))
				{
					if(strcmp(data.attribute("name").value(), "Latitude") == 0)
					{
						inreach_lat = data.child("value").text().as_double();
					}
					else if(strcmp(data.attribute("name").value(), "Longitude") == 0)
					{
						inreach_lon = data.child("value").text().as_double();
					}
					else if(strcmp(data.attribute("name").value(), "Time") == 0)
					{
						inreach_time = data.child("value").text().get();
					}
				}
				if(inreach_lat && inreach_lon)
				{
					std::cout << "\t\t\t\tL.marker([" << *inreach_lat << ',' << *inreach_lon << "]).bindPopup('<b>Inreach " << inreach_time << "</b>'),\n";
				}
			}
		}
		std::cout << "\t\t\t]).addTo(map),\n";
	}
	std::chrono::time_point<std::chrono::system_clock> tp;
	auto parser = date::parse("%FT%TZ", tp);
	constexpr std::array<const char *, 15> colors = {"red", "maroon", "yellow", "olive", "lime", "green", "aqua", "teal", "blue", "navy", "fuchsia", "purple", "crimson", "rosybrown", "gold"};
	unsigned int color_i = 0;
	unsigned int i = 0;
	for(const pugi::xml_node &trk : gpx.children("trk"))
	{
		double min_ele = std::numeric_limits<double>::max(),
		       max_ele = std::numeric_limits<double>::lowest();
		const std::string trk_name = trk.child("name") ? escape_quote(trk.child_value("name")) : std::string{"unnamed track "} + std::to_string(i);
		double trk_distance = 0.0, trk_climb = 0.0, trk_descent = 0.0;
		std::vector<std::tuple<std::chrono::time_point<std::chrono::system_clock>, double>> elevation;
		std::vector<std::tuple<std::chrono::time_point<std::chrono::system_clock>, double>> distance;
		//TODO: reserve vectors
		std::chrono::time_point<std::chrono::system_clock> start_time = std::chrono::time_point<std::chrono::system_clock>::max(), end_time = std::chrono::time_point<std::chrono::system_clock>::min();
		std::cout << "\t\t\t'" << trk_name << "': L.polyline([" << std::setprecision(7);
		for(const pugi::xml_node &trkseg : trk.children("trkseg"))
		{
			double prev_lat = NAN, prev_lon = NAN, prev_ele = NAN, trkseg_climb = 0.0, trkseg_descent = 0.0;
			std::cout << '[';
			for(const pugi::xml_node &trkpt : trkseg.children("trkpt"))
			{
				const double lat = trkpt.attribute("lat").as_double();
				const double lon = trkpt.attribute("lon").as_double();
				std::cout << '[' << lat << ',' << lon << "],";
				min_lat = std::min(min_lat, lat);
				max_lat = std::max(max_lat, lat);
				min_lon = std::min(min_lon, lon);
				max_lon = std::max(max_lon, lon);
				trk_distance += isfinite(prev_lat) && isfinite(prev_lon) ? lat_lon_dist(prev_lat, prev_lon, lat, lon) : 0.0;
				prev_lat = lat;
				prev_lon = lon;
				double ele = NAN;
				if(trkpt.child("ele"))
				{
					ele = trkpt.child("ele").text().as_double() * 3.28084;
					if(isfinite(prev_ele))
					{
						//low-pass filter elevation
						ele = prev_ele * 0.9 + ele * 0.1;

						trkseg_climb += std::max(0.0, ele - prev_ele);
						trkseg_descent += std::max(0.0, prev_ele - ele);
					}
					min_ele = std::min(min_ele, ele);
					max_ele = std::max(max_ele, ele);
					prev_ele = ele;
				}
				if(trkpt.child("time"))
				{
					std::istringstream{trkpt.child("time").text().as_string()} >> parser;
					start_time = std::min(start_time, tp);
					end_time = std::max(end_time, tp);
					if(isfinite(ele))
					{
						elevation.emplace_back(tp, ele);
					}
					distance.emplace_back(tp, trk_distance);
				}
			}
			trk_climb += trkseg_climb;
			trk_descent += trkseg_descent;
			std::cout << "],";
		}
		std::cout << "], {color: '" << colors[color_i++ % colors.size()] << "'}).bindPopup(function(layer) {let container = document.createElement('div'); container.insertAdjacentHTML('beforeend', '<b>" << trk_name << "</b>" << format_links{trk, trk_name};
		if(start_time <= end_time)
		{
			std::cout << "<br>Start Time: " << date::format("%a %F %T", date::floor<std::chrono::seconds>(start_time))
			          << "<br>End Time: " << date::format("%a %F %T", date::floor<std::chrono::seconds>(end_time))
			          << "<br>Duration: " << date::format("%T", date::floor<std::chrono::seconds>(end_time - start_time));
		}
		if(distance.empty())
		{
			std::cout << "<br>Distance: " << std::setprecision(1) << trk_distance << " mi'); ";
		}
		else
		{
			std::cout << "'); let dist_details = document.createElement('details'); dist_details.innerHTML = '<summary>Distance: " << std::setprecision(1) << trk_distance << " mi</summary>'; container.appendChild(dist_details);"
			          << "let dist_canvas = document.createElement('canvas'); dist_canvas.setAttribute('width', '450'); dist_canvas.setAttribute('height', '450'); dist_details.appendChild(dist_canvas); layer.addEventListener('popupopen', function() {new Chart(dist_canvas, {type: 'scatter', options: {legend: {display: false}, datasets: {scatter: {showLine: true, pointRadius: 0}}}, data: {datasets: [{data: [" << std::setprecision(2);
			for(const auto & [time, dist] : distance)
			{
				const unsigned long seconds = std::chrono::duration_cast<std::chrono::seconds>(time - start_time).count();
				std::cout << "{x: " << seconds << ", y: " << dist << "},";
			}
			std::cout << "]}]}});});";

			std::cout << "let speed_details = document.createElement('details'); speed_details.innerHTML = '<summary>Speed: " << std::setprecision(1) << (trk_distance * 3600.0 / std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time).count()) << " mph</summary>'; container.appendChild(speed_details);"
			          << "let speed_canvas = document.createElement('canvas'); speed_canvas.setAttribute('width', '450'); speed_canvas.setAttribute('height', '450'); speed_details.appendChild(speed_canvas); layer.addEventListener('popupopen', function() {new Chart(speed_canvas, {type: 'scatter', options: {legend: {display: false}, datasets: {scatter: {showLine: true, pointRadius: 0}}}, data: {datasets: [{data: [" << std::setprecision(2);
			unsigned long prev_ms;
			double prev_dist = NAN;
			for(const auto & [time, dist] : distance)
			{
				const unsigned long ms = std::chrono::duration_cast<std::chrono::milliseconds>(time - start_time).count();
				if(isfinite(prev_dist))
				{
					const double speed = (dist - prev_dist) * 3600000.0 / (ms - prev_ms);
					std::cout << "{x: " << ms << ", y: " << speed << "},";
				}
				prev_ms = ms;
				prev_dist = dist;
			}
			std::cout << "]}]}});});";
		}
		if(min_ele <= max_ele)
		{
			std::cout << "let ele_details = document.createElement('details'); ele_details.innerHTML = '<summary>Elevation: " << std::setprecision(0) << min_ele << '-' << max_ele << " ft</summary>'; container.appendChild(ele_details);"
			          << "let ele_canvas = document.createElement('canvas'); ele_canvas.setAttribute('width', '450'); ele_canvas.setAttribute('height', '450'); ele_details.appendChild(ele_canvas); layer.addEventListener('popupopen', function() {new Chart(ele_canvas, {type: 'scatter', options: {legend: {display: false}, datasets: {scatter: {showLine: true, pointRadius: 0}}}, data: {datasets: [{data: [" << std::setprecision(2);
			for(const auto & [time, ele] : elevation)
			{
				const unsigned long seconds = std::chrono::duration_cast<std::chrono::seconds>(time - start_time).count();
				std::cout << "{x: " << seconds << ", y: " << ele << "},";
			}
			std::cout << "]}]}});});"
			          << "let climb_details = document.createElement('details'); climb_details.innerHTML = '<summary>Climb/Descent: +" << std::setprecision(0) << trk_climb << "/-" << trk_descent << " ft</summary>'; container.appendChild(climb_details);"
			          << "let climb_canvas = document.createElement('canvas'); climb_canvas.setAttribute('width', '450'); climb_canvas.setAttribute('height', '450'); climb_details.appendChild(climb_canvas); layer.addEventListener('popupopen', function() {new Chart(climb_canvas, {type: 'scatter', options: {legend: {display: false}, datasets: {scatter: {showLine: true, pointRadius: 0}}}, data: {datasets: [{data: [";
			double prev_ele = NAN;
			std::chrono::time_point<std::chrono::system_clock> prev_time;
			std::cout << std::setprecision(2);
			for(const auto & [time, ele] : elevation)
			{
				if(isfinite(prev_ele))
				{
					const unsigned long seconds = std::chrono::duration_cast<std::chrono::seconds>(time - start_time).count();
					const unsigned long dt = std::chrono::duration_cast<std::chrono::seconds>(time - prev_time).count();
					std::cout << "{x: " << seconds << ", y: " << (ele - prev_ele)/dt*3600 << "},";
				}
				prev_ele = ele;
				prev_time = time;
			}
			std::cout << "]}]}});});";
		}
		std::cout << "return container;}, {minWidth: 500, maxWidth: 500}).addTo(map),\n";
	}
	i = 0;
	for(const pugi::xml_node &rte : gpx.children("rte"))
	{
		double min_ele = std::numeric_limits<double>::max(),
		       max_ele = std::numeric_limits<double>::lowest();
		const std::string rte_name = rte.child("name") ? escape_quote(rte.child_value("name")) : std::string{"unnamed route "} + std::to_string(i);
		double rte_distance = 0.0, rte_climb = 0.0, rte_descent = 0.0, prev_lat = NAN, prev_lon = NAN, prev_ele = NAN;
		std::cout << "\t\t\t'" << rte_name << "': L.polyline([" << std::setprecision(7);
		for(const pugi::xml_node &rtept : rte.children("rtept"))
		{
			const double lat = rtept.attribute("lat").as_double();
			const double lon = rtept.attribute("lon").as_double();
			std::cout << '[' << lat << ',' << lon << "],";
			min_lat = std::min(min_lat, lat);
			max_lat = std::max(max_lat, lat);
			min_lon = std::min(min_lon, lon);
			max_lon = std::max(max_lon, lon);
			rte_distance += isfinite(prev_lat) && isfinite(prev_lon) ? lat_lon_dist(prev_lat, prev_lon, lat, lon) : 0.0;
			prev_lat = lat;
			prev_lon = lon;
			if(rtept.child("ele"))
			{
				const double ele = rtept.child("ele").text().as_double() * 3.28084;
				min_ele = std::min(min_ele, ele);
				max_ele = std::max(max_ele, ele);
				if(isfinite(prev_ele))
				{
					rte_climb += std::max(0.0, ele - prev_ele);
					rte_descent += std::max(0.0, prev_ele - ele);
				}
				prev_ele = ele;
			}
		}
		std::cout << "], {color: '" << colors[color_i++ % colors.size()] << "'}).bindPopup('<b>" << rte_name << "</b>" << format_links{rte, rte_name} <<"<br>Distance: " << std::setprecision(1) << rte_distance << "mi";
		if(min_ele < max_ele)
		{
			std::cout << "<br>Elevation: " << static_cast<int>(min_ele) << '-' << static_cast<int>(max_ele) << "ft<br>Climb: " << static_cast<int>(rte_climb) << "ft<br>Descent: " << static_cast<int>(rte_descent) << "ft";
		}
		std::cout << "').addTo(map),\n";
	}
	if(pugi::xml_document overlays_xml; overlays_xml.load_file("overlays/overlays.xml").status == pugi::xml_parse_status::status_ok)
	{
		const pugi::xml_node &overlays = overlays_xml.document_element();
		std::cout << std::setprecision(7);
		for(const pugi::xml_node &overlay : overlays.children("overlay"))
		{
			std::cout << "\t\t\t'Overlay: " << overlay.child_value() << "': L.imageOverlay('overlays/" << overlay.attribute("filename").as_string() << "', [[" << overlay.attribute("lat1").as_double() << ", " << overlay.attribute("lng1").as_double() << "],[" << overlay.attribute("lat2").as_double() << ", " << overlay.attribute("lng2").as_double() << "]], {opacity: 0.5}).addTo(map),\n";
		}
	}
	std::cout << "\t\t};\n"
	             "\t\tmap.fitBounds([[" << std::setprecision(7) << min_lat << ',' << min_lon << "],[" << max_lat << ',' << max_lon << "]]);\n"
	             "\t\tL.control.layers(tiles, overlays).addTo(map);\n"
	             "\t</script>\n"
	             "</body>\n"
	             "</html>\n";
	return 0;
}
