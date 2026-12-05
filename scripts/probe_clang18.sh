#!/usr/bin/env bash
# 诊断矩阵：确定哪个 clang 版本能编过「模块实现单元里实例化 Qt 模板」。
set -u

QT="${QT_ROOT_DIR:?$QT_ROOT_DIR 未设置}"
INC=(-I"$QT/include" -I"$QT/include/QtCore" -I"$QT/include/QtGui" -I"$QT/include/QtBluetooth")
TMP="$(mktemp -d)"

echo "qt: $QT"
echo "已安装 clang: $(ls -d /usr/lib/llvm-* 2>/dev/null | xargs -n1 basename | tr '\n' ' ')"

cat > "$TMP/req_iface.cppm" <<'EOF'
module;
#include <QObject>
export module ProbeReq;
export void probe_lambda(QObject *ctx);
export void probe_stdfunction(QObject *ctx);
EOF

cat > "$TMP/req_impl.cpp" <<'EOF'
module;
#include <QGuiApplication>
#include <QPermissions>
#include <QBluetoothPermission>
#include <functional>
module ProbeReq;
void probe_lambda(QObject *ctx) {
    QBluetoothPermission permission;
    permission.setCommunicationModes(QBluetoothPermission::Access);
    qApp->requestPermission(permission, ctx, [ctx](QPermission perm) { (void)ctx; (void)perm; });
}
void probe_stdfunction(QObject *ctx) {
    QBluetoothPermission permission;
    qApp->requestPermission(permission, ctx, std::function<void(QPermission)>([ctx](QPermission perm) { (void)ctx; (void)perm; }));
}
EOF

cat > "$TMP/conn_iface.cppm" <<'EOF'
module;
#include <QObject>
#include <QBluetoothDeviceInfo>
#include <QBluetoothDeviceDiscoveryAgent>
export module ProbeConn;
export class Sink9 : public QObject {
public:
    void on_dev(const QBluetoothDeviceInfo &) {}
};
export void probe_conn(QBluetoothDeviceDiscoveryAgent *a, Sink9 *s);
EOF

cat > "$TMP/conn_impl.cpp" <<'EOF'
module;
#include <QObject>
#include <QBluetoothDeviceInfo>
#include <QBluetoothDeviceDiscoveryAgent>
module ProbeConn;
void probe_conn(QBluetoothDeviceDiscoveryAgent *a, Sink9 *s) {
    QObject::connect(a, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, s, &Sink9::on_dev);
}
EOF

# 普通 TU 对照（clang-18 已知 PASS）
cat > "$TMP/plain.cpp" <<'EOF'
#include <QGuiApplication>
#include <QPermissions>
#include <QBluetoothPermission>
void probe(QObject *ctx) {
    QBluetoothPermission permission;
    qApp->requestPermission(permission, ctx, [ctx](QPermission perm) { (void)ctx; (void)perm; });
}
EOF

for V in 18 19 20 21 22; do
    CC="clang++-$V"
    command -v "$CC" >/dev/null 2>&1 || { echo "===== clang-$V: 未安装，跳过 ====="; continue; }
    echo "===== clang-$V ($("$CC" --version | head -1)) ====="

    "$CC" -std=c++20 -fsyntax-only "${INC[@]}" "$TMP/plain.cpp" > "$TMP/plain-$V.log" 2>&1 \
        && echo "  plain_TU_lambda           PASS" || echo "  plain_TU_lambda           FAIL"

    "$CC" -std=c++20 -x c++-module --precompile -o "$TMP/req-$V.pcm" "${INC[@]}" "$TMP/req_iface.cppm" > "$TMP/reqi-$V.log" 2>&1 \
        || { echo "  req_iface                 FAIL"; }

    "$CC" -std=c++20 -fsyntax-only -fmodule-file=ProbeReq="$TMP/req-$V.pcm" "${INC[@]}" "$TMP/req_impl.cpp" > "$TMP/req-$V.log" 2>&1 \
        && echo "  impl_unit_req_lambda      PASS" || echo "  impl_unit_req_lambda      FAIL"

    "$CC" -std=c++20 -x c++-module --precompile -o "$TMP/conn-$V.pcm" "${INC[@]}" "$TMP/conn_iface.cppm" > "$TMP/coni-$V.log" 2>&1 \
        || { echo "  conn_iface                FAIL"; }

    "$CC" -std=c++20 -fsyntax-only -fmodule-file=ProbeConn="$TMP/conn-$V.pcm" "${INC[@]}" "$TMP/conn_impl.cpp" > "$TMP/conn-$V.log" 2>&1 \
        && echo "  impl_unit_connect         PASS" || echo "  impl_unit_connect         FAIL"
done

echo "===== 说明 ====="
echo "impl_unit_* 即项目里 src/ble/*.cpp 的编译形态（module X; + import BMI）"
exit 0
