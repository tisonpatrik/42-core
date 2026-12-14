FROM alpine:3.24

RUN apk add --no-cache mariadb mariadb-client \
	&& install -d -o mysql -g mysql /run/mysqld

COPY conf/mariadb-server.cnf /etc/my.cnf.d/mariadb-server.cnf
COPY tools/entrypoint.sh /entrypoint.sh

EXPOSE 3306

ENTRYPOINT ["/entrypoint.sh"]
