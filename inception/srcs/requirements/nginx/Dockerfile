FROM alpine:3.24

ARG DOMAIN_NAME

RUN apk add --no-cache nginx openssl \
	&& ln -sf /dev/stdout /var/log/nginx/access.log \
	&& ln -sf /dev/stderr /var/log/nginx/error.log

RUN openssl req -x509 -newkey rsa:2048 -nodes -days 365 \
		-subj "/CN=$DOMAIN_NAME" -addext "subjectAltName=DNS:$DOMAIN_NAME" \
		-keyout /etc/nginx/inception.key -out /etc/nginx/inception.crt

COPY conf/default.conf /etc/nginx/http.d/default.conf
RUN sed -i "s/DOMAIN_NAME/$DOMAIN_NAME/" /etc/nginx/http.d/default.conf

EXPOSE 443

ENTRYPOINT ["nginx", "-g", "daemon off;"]
