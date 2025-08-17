package com.kleirof.mobiletouchpad;

import android.util.Log;
import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.SocketTimeoutException;
import java.util.ArrayList;
import java.util.List;

public class NetworkDiscovery {
    private static final String TAG = "NetworkDiscovery";
    private static final int DISCOVERY_PORT = 8888; // 与PC端相同的端口
    private static final String DISCOVERY_REQUEST = "DISCOVER_TOUCHPAD_SERVER";
    private static final String DISCOVERY_RESPONSE = "TOUCHPAD_SERVER_RESPONSE";
    private static final int TIMEOUT_MS = 2000;

    public interface DiscoveryListener {
        void onDiscoveryStarted();
        void onDiscoveryFinished(List<DiscoveredService> services);
        void onError(String message);
    }

    public static class DiscoveredService {
        public String deviceName;
        public String ipAddress;

        public DiscoveredService(String deviceName, String ipAddress) {
            this.deviceName = deviceName;
            this.ipAddress = ipAddress;
        }
    }

    public static void discoverServices(DiscoveryListener listener) {
        new Thread(() -> {
            listener.onDiscoveryStarted();
            List<DiscoveredService> discoveredServices = new ArrayList<>();

            try (DatagramSocket socket = new DatagramSocket()) {
                socket.setBroadcast(true);
                socket.setSoTimeout(TIMEOUT_MS);

                // 发送广播请求
                byte[] sendData = DISCOVERY_REQUEST.getBytes();
                DatagramPacket sendPacket = new DatagramPacket(
                        sendData,
                        sendData.length,
                        InetAddress.getByName("255.255.255.255"),
                        DISCOVERY_PORT
                );
                socket.send(sendPacket);

                // 接收响应
                byte[] recvBuf = new byte[1024];
                DatagramPacket receivePacket = new DatagramPacket(recvBuf, recvBuf.length);

                long startTime = System.currentTimeMillis();
                while (System.currentTimeMillis() - startTime < TIMEOUT_MS) {
                    try {
                        socket.receive(receivePacket);
                        String message = new String(receivePacket.getData()).trim();

                        if (message.startsWith(DISCOVERY_RESPONSE)) {
                            String[] parts = message.split(":");
                            if (parts.length >= 2) {
                                String deviceName = parts[1];
                                String ipAddress = receivePacket.getAddress().getHostAddress();
                                discoveredServices.add(new DiscoveredService(deviceName, ipAddress));
                                Log.d(TAG, "Discovered service: " + deviceName + " at " + ipAddress);
                            }
                        }
                    } catch (SocketTimeoutException e) {
                        // 超时是正常的，结束接收
                        break;
                    } catch (IOException e) {
                        Log.e(TAG, "Discovery error: " + e.getMessage());
                        listener.onError("Discovery error: " + e.getMessage());
                        break;
                    }
                }
            } catch (IOException e) {
                Log.e(TAG, "Discovery setup error: " + e.getMessage());
                listener.onError("Discovery setup error: " + e.getMessage());
            }

            listener.onDiscoveryFinished(discoveredServices);
        }).start();
    }
}
