#/bin/bash

dir=/home/jmjatlanta/Development/cpp/latinex_datafeed
start_dir=$dir/latinex_website
build_dir=$dir/build
exe=latinex_website

function clean_app() {
	cd $dir
    rm *.log
}

function start_app() {
	cd $build_dir
    $build_dir/$exe/$exe --docroot $start_dir/docroot --approot $start_dir/approot --http-listen=127.0.0.1:9090 >$dir/$exe.log 2>&1 &
	app_pid=$!
	cd $dir
	sleep 3
	if ps -p $app_pid > /dev/null
	then
		echo "Process successfully running having PID $app_pid"
		echo $app_pid > $exe.pid
	else
		echo "Process stopped before reading a steady state"
	fi
}

function stop_app() {
	cd $dir
	application_pid=$(cat $exe.pid)
	echo "Stopping process, Details:"
	ps -p $application_pid
	if ps -p $application_pid > /dev/null
	then
		echo "Stopping process $application_pid"
		kill -15 $application_pid
		if [ $? -eq 0 ]; then
			echo "Process stopped successfully"
		else
			echo "Failed to stop process having pid $application_pid"
		fi
	else
		echo "Failed to stop process. Process not running"
	fi
}

case "$1" in
	start) start_app ;;
	stop) stop_app ;;
	restart) stop_app; start_app ;;
    clean) clean_app ;;
	*) echo "usage: $0 start|stop|restart" >&2
		exit 1
		;;
esac

