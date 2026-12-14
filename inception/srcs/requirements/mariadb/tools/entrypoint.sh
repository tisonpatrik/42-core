#!/bin/sh
set -eu

# First start: the volume is empty, create the system tables.
if [ ! -d /var/lib/mysql/mysql ]; then
	mariadb-install-db --user=mysql --datadir=/var/lib/mysql --skip-test-db >/dev/null
fi

# The server runs this file on every start before it accepts connections.
# Every statement is safe to repeat. Setting a password for root also turns off
# the default passwordless login through the unix socket.
install -m 600 -o mysql -g mysql /dev/null /run/mysqld/init.sql
cat > /run/mysqld/init.sql <<SQL
ALTER USER 'root'@'localhost' IDENTIFIED BY '$(cat /run/secrets/db_root_password)';
CREATE DATABASE IF NOT EXISTS \`$MYSQL_DATABASE\`;
CREATE USER IF NOT EXISTS '$MYSQL_USER'@'%';
ALTER USER '$MYSQL_USER'@'%' IDENTIFIED BY '$(cat /run/secrets/db_password)';
GRANT ALL PRIVILEGES ON \`$MYSQL_DATABASE\`.* TO '$MYSQL_USER'@'%';
SQL

# exec: mariadbd replaces this shell, becomes PID 1 and receives docker's signals.
exec mariadbd --user=mysql --init-file=/run/mysqld/init.sql
