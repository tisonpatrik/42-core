# Developer documentation

## Set up the environment from scratch

### Virtual machine

`vm/create.sh` creates a Debian 13 machine with Docker, Compose, Buildx, `make`, `git`, a
small desktop (Xfce) and Firefox. It needs libvirt with `virt-install`, KVM, `qemu-img`,
`xorriso` and `curl`, but no root access.

```sh
vm/create.sh                                  # disk in ~/vms
VM_DIR=/sgoinfre/ptison/vms vm/create.sh      # disk elsewhere
```

It takes about five minutes. The machine belongs to the libvirt *user session*. To see it
in virt-manager run `virt-manager -c qemu:///session`, or add the connection with
*File → Add Connection → QEMU/KVM user session*. The user `ptison` is logged in
automatically and can use `sudo` without a password.

To delete the machine:

```sh
virsh -c qemu:///session destroy inception
virsh -c qemu:///session undefine inception
rm ~/vms/inception.qcow2
```

### Without the virtual machine

Install Docker with the Compose and Buildx plugins and `make`, and add
`127.0.0.1 <login>.42.fr` to `/etc/hosts`.

### Configuration and secrets

`make` creates everything that is missing and never overwrites what exists:

| File | Origin |
|---|---|
| `srcs/.env` | Copy of `srcs/.env.example`. Set `LOGIN` here; the domain and the data path follow from it. |
| `secrets/db_password.txt`, `secrets/db_root_password.txt` | Random database passwords. |
| `secrets/credentials.txt` | `WP_ADMIN_PASSWORD=` and `WP_USER_PASSWORD=`. |
| `secrets/ftp_password.txt` | Random FTP password. |
| `secrets/stats_login.txt` | `stats:{PLAIN}` and a random password, the format NGINX reads. |

None of them is in git. An existing `srcs/.env` is never updated: after pulling a version
that adds a variable, copy the new line from `srcs/.env.example`. To use your own passwords, write the files before the first `make`.
Use letters and digits only: the values are inserted into SQL.

## Build and launch

| Command | Effect |
|---|---|
| `make` | Create missing files, build the images, start the stack and wait until it is ready. |
| `make setup` | Only create the missing files and data directories. |
| `make down` | Remove the containers and the network. Data stays. |
| `make ps`, `make logs` | Status and logs. |
| `make clean` | `down`, and remove the images. |
| `make fclean` | `clean`, and remove the volumes **and all data**. Passwords and `.env` stay. |
| `make re` | `fclean`, then `make`. |

The Makefile calls `docker compose -f srcs/docker-compose.yml`; use the same prefix for any
other Compose command.

### What happens on start

1. **mariadb** creates the system tables if the volume is empty. On every start the server
   runs a generated SQL file (`--init-file`) that sets the passwords and creates the
   database and its user if they are missing.
2. **wordpress** starts when `mariadb` is healthy. If the volume is empty it copies
   WordPress into it. `install.php` then installs the site and creates the second user,
   unless that has already been done. `enable-redis.php` activates the cache plugin; if it
   fails, the site starts anyway.
3. **nginx** starts when php-fpm listens on port 9000.

Each entrypoint ends with `exec`, so the daemon is PID 1. The exception is `ftp`: vsftpd
ignores the stop signal as PID 1, so Docker's small init process runs above it
(`init: true`).

### Bonus services

- **redis** stores nothing on disk and is limited to 128 MB. `wp-config.php` checks on
  every request that it answers, and turns the cache off when it does not.
- **ftp** mounts the same volume as WordPress. Its user has uid 82, like `www-data` in the
  `wordpress` container, so both can work with the same files.
- **ui** serves `srcs/requirements/bonus/ui/site/` with darkhttpd. NGINX forwards `/talk/`
  to it.
- **adminer** is one PHP file executed by its own php-fpm. NGINX passes `/adminer/` to it.
- **goaccess** shares the volume `stats_data` with NGINX: NGINX writes `access.log` there,
  GoAccess writes `report.html`. NGINX serves only the report, behind a password, and passes
  the WebSocket `/stats/ws` with live numbers to port 7890. The log is never shortened; to
  start from zero, run `docker exec nginx truncate -s 0 /srv/stats/access.log` and
  `docker restart goaccess`.

## Manage containers and volumes

```sh
docker exec -it wordpress sh                         # shell in a container
docker exec -it mariadb mariadb -u wpuser -p wordpress   # database, asks for the password
docker exec -it mariadb mariadb -u root -p
docker logs -f nginx
docker volume ls
docker volume inspect wordpress_data
docker network inspect inception
```

After changing a Dockerfile or a file in `conf/`, `tools/` or `site/`, run `make` again.

The cache in use:

```sh
docker exec redis redis-cli info stats | grep keyspace   # hits and misses
docker exec redis redis-cli flushall                     # empty it
```

Empty the cache after editing the database directly, otherwise WordPress may show old data.

Check the TLS versions:

```sh
openssl s_client -connect ptison.42.fr:443 -tls1_2 </dev/null   # works
openssl s_client -connect ptison.42.fr:443 -tls1_1 </dev/null   # refused
```

## Where the data is

| Volume | In the container | On the host |
|---|---|---|
| `mariadb_data` | `/var/lib/mysql` | `/home/<login>/data/mariadb` |
| `wordpress_data` | `/var/www/html` | `/home/<login>/data/wordpress` |
| `stats_data` (bonus) | `/srv/stats` | `/home/<login>/data/stats` |

All are named volumes of the `local` driver; its `device` option points to the host
directory. The data therefore survives `make down`, `make clean`, a rebuild and a reboot.
Even `docker volume rm` deletes only Docker's record and leaves the files. Only
`make fclean` deletes them; it does so from a temporary container, because the files belong
to the users of the containers.
