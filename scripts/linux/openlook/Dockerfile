# SDK 1.7.0 supplies aligned OLGX buttons. Keep XView command captions,
# menu spacing and narrow text fields consistent with Native's desktop.
FROM wischner/gcc-x86_64-linux-openlook@sha256:4498bd2e180ba8425570266dbda9dc0740aafdc3ee0867c181bf01739d9da845
COPY menu-spacing.patch button-caption.patch text-scroll-bounds.patch /tmp/
RUN git init /usr/local/src/open-look \
    && cd /usr/local/src/open-look \
    && git remote add origin https://github.com/retro-vault/open-look.git \
    && git fetch --depth 1 origin ae905ff0ac711ffa2597107a89a768a58aa39830 \
    && git checkout --detach FETCH_HEAD \
    && patch -p1 < /tmp/menu-spacing.patch \
    && patch -p1 < /tmp/button-caption.patch \
    && patch -p1 < /tmp/text-scroll-bounds.patch \
    && cmake -S . -B /tmp/native-openlook-build \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/openwin \
        -DOPENLOOK_SYSCONFDIR=/etc/openlook \
    && cmake --build /tmp/native-openlook-build --target xview xview_static olgx olgx_static --parallel 4 \
    && cp /tmp/native-openlook-build/runtime/lib/libxview.so.1.0.0 /usr/openwin/lib/ \
    && cp /tmp/native-openlook-build/runtime/lib/libxview.a /usr/openwin/lib/ \
    && cp /tmp/native-openlook-build/runtime/lib/libolgx.so.1.0.0 /usr/openwin/lib/ \
    && cp /tmp/native-openlook-build/runtime/lib/libolgx.a /usr/openwin/lib/ \
    && ldconfig \
    && rm -rf /tmp/native-openlook-build /usr/local/src/open-look /tmp/menu-spacing.patch /tmp/button-caption.patch /tmp/text-scroll-bounds.patch
