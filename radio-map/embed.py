from pathlib import Path as P
import os
d=P(os.getenv("MAP_DEPS","radio-map/node_modules"))
p=P('radio-map/map.html').read_text()
for key,file in [('LEAFLET','leaflet/dist/leaflet.css'),('LEAFLETJS','leaflet/dist/leaflet.js'),('SAT','satellite.js/dist/satellite.min.js')]:
 p=p.replace('/*'+key+'*/',(d/file).read_text()+'\n')
P('build/map/page.h').write_text('static const char mapPage[]=R"SDRMAP('+p+')SDRMAP";')
