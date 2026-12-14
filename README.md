# latinex_website

The web front end for the Latinex Proof-Of-Concept. It is a C++17 application built on the
[Wt (Witty)](https://www.webtoolkit.eu/wt) web toolkit and styled with
[W3.CSS](https://www.w3schools.com/w3css/). The user interface is in Spanish.

The site has three parts:

- **Account opening** for new investors.
- **Client login** for existing investors.
- **Back office** where staff review and approve new accounts.

> **Note:** This is a subproject of `latinex_datafeed`. It cannot be built on its own: it
> compiles source files, generated protobuf code and headers from the parent repository.

## Applications

One `Wt::WServer` process (`latinex_website.cpp`) serves three independent Wt applications:

| URL      | Class                               | Title         | Description |
|----------|-------------------------------------|---------------|-------------|
| `/`      | `NewClient` (`new_client.h`)         | Cuenta Nueva  | Sign-up form (name, cédula, email, password). It sends a `REGISTER` protobuf message to the datafeed server over a websocket (`ws://127.0.0.1:8000`) and shows the result. |
| `/login` | `RegularClient` (`regular_client.h`) | Mi Cuenta     | Client login and account summary. **This is still a placeholder:** the login does not authenticate yet, and the summary shows sample data. |
| `/admin` | `AdminClient` (`admin_client.h`)     | (back office) | Staff (*Representante*) login, task inbox and account review. It reads and writes MySQL directly. |

### Back-office workflow

Admin pages are implemented as *activities* in `activity/`. Each one subclasses the abstract
`Activity` class (`activity/activity.h`) and implements `show(container)`.

| Internal path    | Activity        | Purpose |
|------------------|-----------------|---------|
| `/`              | (login form)    | Staff log in with their name (`nombre`) and password, which are checked against the `Representante` table. |
| `/page1`         | `ListInbox`     | Lists investors waiting for review (`inversionista_status_id IN (1, 3, 4)`). |
| `/reviewAccount` | `AccountReview` | Shows an investor's details, identity documents and accounts. Staff can approve the account and set funded balances, which are stored as integer cents. |
| `/ec`            | (error page)    | Shows the most recent error message. |

## Repository layout

```
latinex_website.cpp   main(): creates the WServer and registers the three entry points
new_client.h          "/" new-account application
regular_client.h      "/login" client application
admin_client.h        "/admin" back-office application
activity/             back-office pages (Activity subclasses)
html_util.{h,cpp}     helpers for building Wt widgets (text, line breaks, table cells, links)
w3.css, w3.js         W3.CSS framework, served from the docroot
wt_config.xml         Wt configuration (adds the responsive viewport meta tag)
webserver.sh          start / stop / restart / clean script
CMakeLists.txt        build definition (used through the parent project)
```

## Dependencies

- A C++17 compiler and CMake 3.2 or newer
- [Wt 4](https://www.webtoolkit.eu/wt), built and installed with `libwt` and `libwthttp`
- Boost 1.62 or newer
- Protocol Buffers
- MySQL Connector/C++ (`libmysqlcppconn`)
- From the parent `latinex_datafeed` tree:
  - `datafeed_websocket_client.*` (websocket client to the datafeed server)
  - `db/` (`DbConnection` and the `Account`, `Inversionista`, `Inversionista_identidad`
    and `Representante` models)
  - `latinex_exchange/src` (`latinex_config`, `logger`)
  - generated protobuf sources in `build/` (`account`, `lists`, `login`, `order`, `stock`,
    `subscription`)
  - `rapidjson`
- [websocketpp](https://github.com/zaphoyd/websocketpp), checked out two levels above this
  directory (`../../websocketpp`)

## Building

1. Check out this repository as `latinex_website/` inside the `latinex_datafeed` tree.
2. Edit the paths at the top of `CMakeLists.txt` to match your machine. They are
   hard-coded for a Linux host:

   ```cmake
   set(DEV_DIR /home/jmjatlanta/Development/cpp)
   set(WT_DIR ${DEV_DIR}/wt_install)                    # Wt install prefix
   set(MYSQL_LIB_DIR /usr/lib/x86_64-linux-gnu)         # location of libmysqlcppconn
   ```

3. Build from the parent project, which generates the protobuf sources this target needs:

   ```sh
   cd latinex_datafeed
   mkdir -p build && cd build
   cmake ..
   make latinex_website
   ```

   The executable is written to `latinex_datafeed/build/latinex_website/latinex_website`.

## Running

The website needs two other services to be running:

- the **datafeed websocket server** on `127.0.0.1:8000`, used to register new accounts
- the **MySQL database**, used by the back office. The connection settings come from
  `DbConnection` and `latinex_config` in the parent project.

### With the script

`webserver.sh` assumes the parent tree is at
`/home/jmjatlanta/Development/cpp/latinex_datafeed`. If yours is somewhere else, change
`dir` at the top of the script.

```sh
./webserver.sh start     # start in the background; writes latinex_website.pid
./webserver.sh stop      # stop the process listed in latinex_website.pid
./webserver.sh restart
./webserver.sh clean     # delete *.log in the parent directory
```

Output is written to `latinex_datafeed/latinex_website.log`.

### By hand

```sh
cd latinex_datafeed/build
./latinex_website/latinex_website \
    --docroot ../latinex_website \
    --http-listen=127.0.0.1:9090 \
    -c ../latinex_website/wt_config.xml
```

`--docroot` must point to this directory so that `w3.css` is served. Once the server is
running, open:

- http://127.0.0.1:9090/: open a new account
- http://127.0.0.1:9090/login: client login
- http://127.0.0.1:9090/admin: back office

The server only listens on localhost. To make it public, put it behind a reverse proxy
that terminates TLS.

## Known limitations

- The `/login` client application is a placeholder and does not authenticate.
- The admin login builds its SQL `WHERE` clause by joining the user's input into the string,
  and it compares passwords as plain text. This allows SQL injection and must be fixed
  (with prepared statements and hashed passwords) before the site is exposed beyond
  localhost.
- Build and run paths are hard-coded for a single Linux development machine.

## Adding a back-office page

1. Create a class in `activity/` that derives from `Activity` and implements
   `show(Wt::WContainerWidget*)`. Set `completed = true` when the page is done so
   `AdminClient` can release it.
2. Add a value to `AdminClient::Path`, then map it in `to_path()` / `to_string()` and
   handle it in `onInternalPathChange()`.
3. Add the `.cpp` file to `add_executable` in `CMakeLists.txt`.
