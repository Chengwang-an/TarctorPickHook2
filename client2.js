function setupWebSocket(path, elementId) {
    const socket = new WebSocket(`ws://127.0.0.1:2547/ws`, path);

    socket.onopen = () => {
        console.log(`WebSocket (${path}) 已连接`);
    };

    socket.onmessage = (event) => {
        const raw = event.data;
        try {
        const parsed = JSON.parse(raw);
        const target = document.getElementById(elementId);
            if (target) {
                target.textContent = JSON.stringify(parsed, null, 2);
            } else {
                console.warn(`元素 #${elementId} 不存在，无法显示 JSON`);
            }
        } catch (err) {
        // 不是 JSON，直接打印字符串
            console.log(`WebSocket (${path}) 收到字符串:`, raw);

            console.log(`WebSocket (${path}) 收到字符串:`, raw);
        }
    };

    socket.onerror = (error) => {
        console.error(`WebSocket (${path}) 错误:`, error);
    };

    socket.onclose = () => {
        console.warn(`WebSocket (${path}) 已关闭`);
    };
}

// 注意：以下假设后端通过子协议区分 ws_connect_sor / ws_connect_ele
setupWebSocket("ws_connect_sor", "sorDisplay");
setupWebSocket("ws_connect_ele", "eleDisplay");

const actSocket = new WebSocket("ws://127.0.0.1:2547/ws","ws_connect_act");

actSocket.onmessage = (event) => {
    const raw = event.data;
    try {
        const parsed = JSON.parse(raw);
        console.log("ACT 收到 JSON：", parsed);
    } catch {
        // 就你说的“后端返回的是字符串”，走这里打印
        console.log("ACT 收到字符串：", raw);
    }
};

function sendToAct() {
    const input = document.getElementById("jsonInput").value;
    try {
        const parsed = JSON.parse(input); // 校验是否是合法 JSON
        actSocket.send(JSON.stringify(parsed));  // 重新格式化发送
        console.log("Sent:", parsed);
    } catch (e) {
        alert("Invalid JSON format: " + e.message);
    }
}