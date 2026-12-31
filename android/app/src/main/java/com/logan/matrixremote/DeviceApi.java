package com.logan.matrixremote;

import org.json.JSONObject;
import java.net.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.Map;

final class DeviceApi {
    static String validateHost(String input) throws IOException {
        String host=input.trim();
        if(host.equals("matrix-scoreboard.local")) return host;
        String[] octets=host.split("\\.");
        if(octets.length!=4) throw new IOException("Enter the scoreboard's local IP address, without http://");
        int[] ip=new int[4];
        for(int i=0;i<4;i++) {
            if(!octets[i].matches("[0-9]{1,3}")) throw new IOException("Invalid IP address");
            ip[i]=Integer.parseInt(octets[i]); if(ip[i]>255) throw new IOException("Invalid IP address");
        }
        if(!(ip[0]==10 || (ip[0]==192 && ip[1]==168) || (ip[0]==172 && ip[1]>=16 && ip[1]<=31)))
            throw new IOException("Use a private home-network IP address");
        return host;
    }
    static JSONObject request(String host,String key,Map<String,String> values) throws Exception {
        return request(host,key,values,null);
    }
    private static JSONObject request(String host,String key,Map<String,String> values,android.net.Network network) throws Exception {
        JSONObject json=exchange(host,key,values,network,values==null?"/api/state":"/api/settings");
        if(!json.getString("device").equals("matrix-remote") || json.getInt("api")!=2) throw new IOException("Live-score firmware v2 is required; update the ESP32 first");
        if(!json.getBoolean("ready")) throw new IOException("ESP32 is online, but its matrix driver failed to initialize");
        return json;
    }
    static JSONObject playScoreTest(String host,String key,int effect) throws Exception {
        JSONObject reply=exchange(host,key,java.util.Collections.singletonMap("effect",String.valueOf(effect)),null,"/api/demo/score");
        if(!reply.optBoolean("demo") || reply.optInt("effect",-1)!=effect) throw new IOException("Update the scoreboard firmware for celebration selection.");
        return reply;
    }
    static void playOpponentTest(String host,String key,int effect) throws Exception {
        Map<String,String> values=new java.util.LinkedHashMap<>();
        values.put("effect",String.valueOf(effect)); values.put("opponent","1");
        JSONObject reply=exchange(host,key,values,null,"/api/demo/score");
        if(!reply.optBoolean("demo") || !reply.optBoolean("opponent") || reply.optInt("effect",-1)!=effect) throw new IOException("Update the scoreboard firmware for opponent animation selection.");
    }
    private static JSONObject exchange(String host,String key,Map<String,String> values,android.net.Network network,String path) throws Exception {
        validateHost(host);
        if(!key.matches("[a-fA-F0-9]{16}")) throw new IOException("Enter the 16-character pairing key shown by the ESP32");
        URL url=new URL("http://"+host+path);
        HttpURLConnection connection=(HttpURLConnection)(network==null?url.openConnection(Proxy.NO_PROXY):network.openConnection(url,Proxy.NO_PROXY));
        connection.setConnectTimeout(4000); connection.setReadTimeout(4000); connection.setInstanceFollowRedirects(false);
        connection.setRequestProperty("X-Matrix-Key",key.toLowerCase(java.util.Locale.ROOT));
        try {
            if(values!=null) {
                connection.setRequestMethod("POST"); connection.setDoOutput(true);
                connection.setRequestProperty("Content-Type","application/x-www-form-urlencoded; charset=UTF-8");
                StringBuilder form=new StringBuilder();
                for(Map.Entry<String,String> item:values.entrySet()) {
                    if(form.length()>0) form.append('&');
                    form.append(URLEncoder.encode(item.getKey(),"UTF-8")).append('=').append(URLEncoder.encode(item.getValue(),"UTF-8"));
                }
                byte[] bytes=form.toString().getBytes(StandardCharsets.UTF_8); connection.setFixedLengthStreamingMode(bytes.length);
                try(OutputStream out=connection.getOutputStream()) { out.write(bytes); }
            }
            int status=connection.getResponseCode();
            if(status==401) throw new IOException("Pairing key was rejected");
            if(path.equals("/api/demo/score") && status==409) throw new IOException("Turn the display on or wait for the current celebration to finish.");
            if(path.equals("/api/demo/score") && status==404) throw new IOException("Update the scoreboard firmware to play a score test.");
            if(status!=200) throw new IOException("Scoreboard returned HTTP "+status);
            StringBuilder body=new StringBuilder();
            try(BufferedReader reader=new BufferedReader(new InputStreamReader(connection.getInputStream(),StandardCharsets.UTF_8))) {
                char[] chunk=new char[2048]; int count;
                while((count=reader.read(chunk))!=-1) { body.append(chunk,0,count); if(body.length()>131072) throw new IOException("Unexpected device response"); }
            }
            return new JSONObject(body.toString());
        } finally { connection.disconnect(); }
    }

    static void provision(android.net.ConnectivityManager manager,String key,String ssid,String password) throws Exception {
        android.net.Network setup=null;
        for(android.net.Network network:manager.getAllNetworks()) {
            android.net.NetworkCapabilities capabilities=manager.getNetworkCapabilities(network);
            android.net.LinkProperties properties=manager.getLinkProperties(network);
            if(capabilities==null || properties==null || !capabilities.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI)) continue;
            for(android.net.LinkAddress address:properties.getLinkAddresses()) {
                if(address.getAddress().getHostAddress().startsWith("192.168.4.")) setup=network;
            }
        }
        if(setup==null) throw new IOException("Join the scoreboard’s setup Wi-Fi and choose Stay connected, then try again.");
        // Authenticate the scoreboard over its setup network before sending home credentials.
        request("192.168.4.1",key,null,setup);
        HttpURLConnection connection=(HttpURLConnection)setup.openConnection(new URL("http://192.168.4.1/wifi"),Proxy.NO_PROXY);
        connection.setConnectTimeout(4000); connection.setReadTimeout(4000); connection.setInstanceFollowRedirects(false);
        connection.setRequestMethod("POST"); connection.setDoOutput(true);
        connection.setRequestProperty("Content-Type","application/x-www-form-urlencoded");
        byte[] body=("ssid="+URLEncoder.encode(ssid,"UTF-8")+"&password="+URLEncoder.encode(password,"UTF-8")).getBytes(StandardCharsets.UTF_8);
        connection.setFixedLengthStreamingMode(body.length);
        try {
            try(OutputStream out=connection.getOutputStream()) { out.write(body); }
            if(connection.getResponseCode()!=200) throw new IOException("The scoreboard rejected the Wi-Fi details. Check the network name and password.");
        } finally { connection.disconnect(); }
    }
}
