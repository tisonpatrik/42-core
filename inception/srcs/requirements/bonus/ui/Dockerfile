FROM alpine:3.24

RUN apk add --no-cache darkhttpd

# Served under /talk/, the path nginx forwards here.
COPY site /srv/www/talk

USER darkhttpd

EXPOSE 8080

ENTRYPOINT ["darkhttpd", "/srv/www", "--port", "8080", "--no-listing"]
