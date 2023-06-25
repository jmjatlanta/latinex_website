#/bin/bash

cd build
./latinex_website --docroot ../ --http-listen=127.0.0.1:9090 -c ../wt_config.xml > latinex_website.log 2>&1 &
