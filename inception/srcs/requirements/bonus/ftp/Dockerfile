FROM alpine:3.24

RUN apk add --no-cache vsftpd

COPY conf/vsftpd.conf /etc/vsftpd/vsftpd.conf
COPY conf/vsftpd.pam /etc/pam.d/vsftpd
COPY tools/entrypoint.sh /entrypoint.sh

EXPOSE 21 21100-21110

ENTRYPOINT ["/entrypoint.sh"]
