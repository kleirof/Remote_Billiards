package com.kleirof.mobiletouchpad;

import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;
import androidx.annotation.NonNull;
import androidx.recyclerview.widget.RecyclerView;
import java.util.List;

public class DeviceListAdapter extends RecyclerView.Adapter<DeviceListAdapter.DeviceViewHolder> {

    private List<NetworkDiscovery.DiscoveredService> devices;
    private OnDeviceClickListener listener;

    // 点击事件接口
    public interface OnDeviceClickListener {
        void onDeviceClick(NetworkDiscovery.DiscoveredService device);
    }

    // 构造函数
    public DeviceListAdapter(List<NetworkDiscovery.DiscoveredService> devices, OnDeviceClickListener listener) {
        this.devices = devices;
        this.listener = listener;
    }

    @NonNull
    @Override
    public DeviceViewHolder onCreateViewHolder(@NonNull ViewGroup parent, int viewType) {
        // 使用Android内置的simple_list_item_2布局
        View view = LayoutInflater.from(parent.getContext())
                .inflate(android.R.layout.simple_list_item_2, parent, false);
        return new DeviceViewHolder(view);
    }

    @Override
    public void onBindViewHolder(@NonNull DeviceViewHolder holder, int position) {
        NetworkDiscovery.DiscoveredService device = devices.get(position);

        // 设置设备名称和IP地址
        holder.deviceName.setText(device.deviceName);
        holder.deviceIp.setText(device.ipAddress);

        // 设置点击事件
        holder.itemView.setOnClickListener(v -> {
            if (listener != null && position != RecyclerView.NO_POSITION) {
                listener.onDeviceClick(device);
            }
        });
    }

    @Override
    public int getItemCount() {
        return devices != null ? devices.size() : 0;
    }

    // 更新设备列表数据
    public void updateDevices(List<NetworkDiscovery.DiscoveredService> newDevices) {
        this.devices = newDevices;
        notifyDataSetChanged();
    }

    // ViewHolder内部类
    static class DeviceViewHolder extends RecyclerView.ViewHolder {
        TextView deviceName;
        TextView deviceIp;

        public DeviceViewHolder(@NonNull View itemView) {
            super(itemView);
            // simple_list_item_2布局有两个TextView: text1和text2
            deviceName = itemView.findViewById(android.R.id.text1);
            deviceIp = itemView.findViewById(android.R.id.text2);
        }
    }
}