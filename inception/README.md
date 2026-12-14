*This project has been created as part of the 42 curriculum by ptison.*

# Inception

## Description

Inception is a small web infrastructure built with Docker Compose inside a virtual
machine. It serves a WordPress site over HTTPS. Each service runs in its own container,
built from its own Dockerfile on top of plain Alpine Linux; no ready-made service image
is used.

```
            443 (TLS 1.2 / 1.3)
 browser ─────────────► nginx ────────► wordpress ────────► mariadb
                          │     9000   (php-fpm)    3306       │
                          │ read-only     │                    │
                          └──► wordpress_data ◄──┘       mariadb_data
                          /home/ptison/data/wordpress   /home/ptison/data/mariadb
```

| Service | Role |
|---|---|
| `nginx` | The only entry point. Terminates TLS, serves static files, passes PHP to `wordpress`. |
| `wordpress` | WordPress executed by php-fpm. Installs the site on first start. |
| `mariadb` | Database of the site. Reachable only from the Docker network. |

Bonus services, which the site does not depend on:

| Service | Role |
|---|---|
| `redis` | Keeps WordPress' object cache in memory, so pages need fewer database queries. |
| `ftp` | FTP access (vsftpd) to the files of the site, from this machine only. |
| `ui` | Static website without PHP: the slides of a talk, at <https://ptison.42.fr/talk/>. |
| `adminer` | Database administration in the browser, at <https://ptison.42.fr/adminer>. |
| `goaccess` | Live statistics of visits, made from the access log of NGINX, at <https://ptison.42.fr/stats/>. |

## Instructions

Requirements: Docker with the Compose and Buildx plugins, `make`, an Internet connection
for the first build, and `ptison.42.fr` pointing to `127.0.0.1` in `/etc/hosts`.
`vm/create.sh` creates a virtual machine that already has all of this.

```sh
make          # generate passwords, build the images, start everything
make down     # stop; data is kept
make fclean   # remove containers, images, volumes and all site data
```

Then open <https://ptison.42.fr>. The certificate is self-signed, so the browser shows a
warning. Passwords are in `secrets/`.

More detail: [USER_DOC.md](USER_DOC.md) for using the site, [DEV_DOC.md](DEV_DOC.md) for
working on the project.

## Project description

### Use of Docker and sources included

| Path | Content |
|---|---|
| `Makefile` | Prepares configuration, passwords and data directories, then calls Compose. |
| `srcs/docker-compose.yml` | Services, network, volumes and secrets. |
| `srcs/.env.example` | Template for `srcs/.env` (no passwords). |
| `srcs/requirements/<service>/` | `Dockerfile`, `conf/` (configuration), `tools/` (scripts) of one service. |
| `srcs/requirements/bonus/<service>/` | The same for the bonus services. |
| `secrets/` | Generated passwords. Ignored by git. |
| `vm/` | Creates the virtual machine (Debian cloud image + cloud-init). |

### Main design choices

- **Alpine 3.24**, the penultimate stable release. Images stay small and packages come
  from the distribution.
- **One process per container, as PID 1.** Entrypoint scripts only prepare the service and
  end with `exec`, so the daemon replaces the shell, runs in the foreground and receives
  the stop signal from Docker directly.
- **Start order through health checks, not waiting loops.** WordPress starts when the
  database answers a query; NGINX starts when php-fpm listens.
- **Scripts can run on every start.** They create only what is missing, so the same code
  handles the first start, a restart and a crash.
- **No password in an image or in the WordPress files.** `wp-config.php` reads the
  database password from the Docker secret at run time.

- **A bonus service never takes the site down.** Without `redis` WordPress works without
  the cache, and NGINX looks up the others only when somebody asks for them.
- **Statistics stay here.** WordPress does not show who visits the site, which pages are
  missing or whether somebody guesses passwords. GoAccess reads it from the log NGINX
  writes anyway, so visitors are not reported to another company, as with Google Analytics.

### Virtual Machines vs Docker

A virtual machine emulates hardware and runs a complete operating system with its own
kernel. It is strongly isolated, but takes gigabytes and boots in tens of seconds. A
container is a group of processes on the host's kernel, separated by namespaces and
limited by cgroups. It carries only the application and its libraries, so it is small and
starts almost immediately, but it shares the kernel with the host. Here both are used: the
VM provides a disposable machine, Docker splits the services inside it.

### Secrets vs Environment Variables

Environment variables suit ordinary configuration (domain, database name). They are a poor
place for passwords: they are visible in `docker inspect`, are inherited by child
processes and easily end up in logs. A Docker secret is a file mounted at
`/run/secrets/<name>`, only in the containers that list it. This project keeps
configuration in `srcs/.env` and every password in a secret.

### Docker Network vs Host Network

With the host network a container shares the host's interfaces: every port it opens is open
on the host and two services cannot use the same port. A Docker bridge network is private.
Containers find each other by service name through Docker's DNS, and only published ports
are reachable from outside. Here that is port 443 of `nginx`. The bonus `ftp` service adds
its own ports, published on `127.0.0.1` only.

### Docker Volumes vs Bind Mounts

A bind mount puts a given host path into a container; Docker does not manage it. A named
volume is an object managed by Docker (`docker volume ls`, `inspect`, `rm`) that services
refer to by name. The subject requires named volumes with data in `/home/ptison/data`, so
`mariadb_data`, `wordpress_data` and the bonus `stats_data` are named volumes of the `local`
driver whose `device` option selects that directory.

## Resources

- [Docker documentation](https://docs.docker.com/): [Dockerfile best practices](https://docs.docker.com/build/building/best-practices/), [Compose file reference](https://docs.docker.com/reference/compose-file/), [secrets in Compose](https://docs.docker.com/compose/how-tos/use-secrets/), [volumes](https://docs.docker.com/engine/storage/volumes/)
- [NGINX: configuring HTTPS servers](https://nginx.org/en/docs/http/configuring_https_servers.html)
- [MariaDB server system variables](https://mariadb.com/docs/server/server-management/variables-and-modes/server-system-variables)
- [PHP-FPM configuration](https://www.php.net/manual/en/install.fpm.configuration.php)
- [WordPress: editing wp-config.php](https://developer.wordpress.org/advanced-administration/wordpress/wp-config/)
- [Redis: key eviction](https://redis.io/docs/latest/develop/reference/eviction/), [Redis Object Cache plugin](https://wordpress.org/plugins/redis-cache/)
- [Adminer](https://www.adminer.org/en/)
- [GoAccess manual](https://goaccess.io/man), [NGINX as a WebSocket proxy](https://nginx.org/en/docs/http/websocket.html)
- [vsftpd.conf manual](https://security.appspot.com/vsftpd/vsftpd_conf.html)
- [cloud-init documentation](https://docs.cloud-init.io/)
- [Alpine Linux releases](https://alpinelinux.org/releases/)

### How AI was used

Claude Code (Anthropic) was used throughout the project: to discuss the architecture and
the choice of tools, to write the Dockerfiles, configuration, entrypoint scripts, Makefile
and virtual machine setup, to test the result against the subject and the evaluation
sheet, and to draft this documentation. Decisions about the tools and the structure were
made by the author.
