# User documentation

For the person who uses or administers the site. Run all commands in the directory that
contains the `Makefile`.

## What the stack provides

| Service | What it does for you |
|---|---|
| `nginx` | Serves the site at <https://ptison.42.fr>. There is no plain `http://` version. |
| `wordpress` | The site itself and its administration panel. |
| `mariadb` | Stores posts, pages, comments and users. Not reachable from outside. |
| `redis` | Makes the site faster by remembering data from the database. |
| `ftp` | Gives access to the files of the site over FTP. |
| `ui` | Serves the slides at <https://ptison.42.fr/talk/>. |
| `adminer` | Shows and edits the database in the browser. |
| `goaccess` | Shows live statistics of visits. |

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
- Slides: <https://ptison.42.fr/talk/> (move with the arrow keys)
- Database administration: <https://ptison.42.fr/adminer>
- Statistics: <https://ptison.42.fr/stats/>

The browser warns about the certificate because it is self-signed. Choose *Advanced* and
continue.

If the address is not found, `/etc/hosts` is missing this line:

```
127.0.0.1 ptison.42.fr
```

## Look into the database

Open <https://ptison.42.fr/adminer> and log in as `wpuser` with the password from
`secrets/db_password.txt`. The server `mariadb` is already filled in; the database is
`wordpress`. The `root` account is refused here on purpose: it works only inside the
`mariadb` container.

WordPress remembers data in the cache, so a change made here may not show on the site until
you press *Settings → Redis → Flush Cache* in the administration panel.

## See who visits the site

Open <https://ptison.42.fr/stats/> and log in as `stats`. The password is the part after
`{PLAIN}` in `secrets/stats_login.txt`:

```sh
cut -d} -f2 secrets/stats_login.txt
```

The numbers change by themselves while people use the site; the green dot on the left means
that the page is connected. Try an address that does not exist, for example
<https://ptison.42.fr/nothing-here/>, and look at the panel *Not Found URLs (404s)*. Visits
to the statistics are not counted.

## Access the files over FTP

Connect to `127.0.0.1`, port 21, as `ftpuser`, from the machine where the stack runs (other
machines cannot connect, because FTP does not encrypt passwords). You see only the
directory of the site. For example, to upload a picture:

```sh
curl --user "ftpuser:$(cat secrets/ftp_password.txt)" \
     -T picture.jpg ftp://127.0.0.1/wp-content/uploads/
```

It is then at `https://ptison.42.fr/wp-content/uploads/picture.jpg`.

## Check the cache

In the administration panel open *Settings → Redis*. The status must be *Connected*. If
`redis` is stopped, the site keeps working, only without the cache.

## Credentials

Passwords are generated on the first `make` and stored only on this machine, in `secrets/`.

| Account | User name | Password |
|---|---|---|
| WordPress administrator | `boss` | `WP_ADMIN_PASSWORD` in `secrets/credentials.txt` |
| WordPress editor | `writer` | `WP_USER_PASSWORD` in `secrets/credentials.txt` |
| Database user | `wpuser` | `secrets/db_password.txt` |
| Database root | `root` | `secrets/db_root_password.txt` |
| FTP | `ftpuser` | `secrets/ftp_password.txt` |
| Statistics | `stats` | `secrets/stats_login.txt`, after `{PLAIN}` |

User names are set in `srcs/.env`.

**Change a WordPress password** in the administration panel under *Users*. The files in
`secrets/` are used only when the site is installed, so they keep the original password.

**Change a database or FTP password** by editing its file in `secrets/` (letters and digits only)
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

All eight services must be `Up`, and `mariadb` and `wordpress` also `(healthy)`. Then open
the site in the browser.

If something is wrong, `make logs` shows the messages of all services (leave with Ctrl+C).
