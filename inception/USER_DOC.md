# User documentation

For the person who uses or administers the site. Run all commands in the directory that
contains the `Makefile`.

## What the stack provides

| Service | What it does for you |
|---|---|
| `nginx` | Serves the site at <https://ptison.42.fr>. There is no plain `http://` version. |
| `wordpress` | The site itself and its administration panel. |
| `mariadb` | Stores posts, pages, comments and users. Not reachable from outside. |

## Start and stop

```sh
make         # start (the first start builds everything and takes a few minutes)
make down    # stop; the site and its content are kept
```

After a crash the services restart by themselves. After a reboot of the machine they come
back too, unless you stopped them with `make down`; `make` is always safe to run again.

`make fclean` **deletes the whole site** including its content. Use it only to start over.

## Open the site

- Site: <https://ptison.42.fr>
- Administration panel: <https://ptison.42.fr/wp-admin>

The browser warns about the certificate because it is self-signed. Choose *Advanced* and
continue.

If the address is not found, `/etc/hosts` is missing this line:

```
127.0.0.1 ptison.42.fr
```

## Credentials

Passwords are generated on the first `make` and stored only on this machine, in `secrets/`.

| Account | User name | Password |
|---|---|---|
| WordPress administrator | `boss` | `WP_ADMIN_PASSWORD` in `secrets/credentials.txt` |
| WordPress editor | `writer` | `WP_USER_PASSWORD` in `secrets/credentials.txt` |
| Database user | `wpuser` | `secrets/db_password.txt` |
| Database root | `root` | `secrets/db_root_password.txt` |

User names are set in `srcs/.env`.

**Change a WordPress password** in the administration panel under *Users*. The files in
`secrets/` are used only when the site is installed, so they keep the original password.

**Change a database password** by editing its file in `secrets/` (letters and digits only)
and then running `make down` and `make`. Restarting only one container is not enough: the
others would keep using the old password.

**After cloning the repository again** new passwords are generated, but a site that already
exists in `/home/ptison/data` keeps its old WordPress passwords. Either copy `secrets/` from
the previous clone, or run `make fclean` first to start with an empty site.

Never commit the content of `secrets/` or `srcs/.env` to git. Both are in `.gitignore`.

## Check that everything works

```sh
make ps
```

All three services must be `Up`, and `mariadb` and `wordpress` also `(healthy)`. Then open
the site in the browser.

If something is wrong, `make logs` shows the messages of all services (leave with Ctrl+C).
