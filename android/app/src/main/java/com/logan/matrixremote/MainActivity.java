package com.logan.matrixremote;

import android.app.Activity;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.graphics.drawable.Drawable;
import java.util.*;
import java.io.InputStream;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONObject;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.widget.*;

/** Native local controller. NFL data comes from the ESP32, not the phone. */
public final class MainActivity extends Activity {
    private static final String[] LAYOUTS={"Classic","Compact","Team Spotlight","Dynamic"};
    private static final String[] SCORE_EFFECTS={"Confetti burst","End-zone dive","Logo reveal","Stadium wave","Team-color bands","Fireworks","Goalpost kick","Victory flag","Score wheel","Star trail","Stadium lights","Rocket trail"};
    private static final int ALL_SCORE_EFFECTS=(1 << SCORE_EFFECTS.length)-1;
    private static final String[] OPPONENT_EFFECTS={"Boo","Sad face","Angry face","Shocked face","Crying face","Deflated football","Broken heart","Crossed-out circle","Warning","Rain","Facepalm","Oh no"};
    private int nextScoreTest=0, nextOpponentTest=0;
    private static final int BG = Color.rgb(16,21,29), CARD = Color.rgb(27,36,48);
    private static final int WHITE = Color.rgb(240,245,250), MUTED = Color.rgb(170,185,202);
    private static final int ACCENT = Color.rgb(101,224,170);
    private String[] GAMES={}, SCORES={}, CLOCKS={}, IDS={}, STATES={}, STATUSES={};
    private String[][] MATCHUPS={}, POINTS={};
    private int[][] COLORS={};
    private long[] STARTS={};
    private String feedMessage="Connect to the scoreboard to load NFL games";
    private boolean feedStale=true;
    private long feedUpdated=0, lastReadElapsed=0;
    private int pollSeconds=300;
    private final Runnable pollDevice=new Runnable() {
        public void run() {
            if(resumed && tab.equals("Home") && !link.getString("host","").isEmpty()) contactDevice(false,null,null,false);
            if(resumed) timer.postDelayed(this,15000);
        }
    };
    private static final String[] TEAMS = {"ARI","ATL","BAL","BUF","CAR","CHI","CIN","CLE","DAL","DEN","DET","GB","HOU","IND","JAX","KC","LAC","LAR","LV","MIA","MIN","NE","NO","NYG","NYJ","PHI","PIT","SEA","SF","TB","TEN","WAS"};
    private SharedPreferences prefs;
    private SharedPreferences link;
    private final ExecutorService network=Executors.newSingleThreadExecutor();
    private boolean busy=false;
    private String connectionMessage="Not connected · open Settings to pair";
    private TextView linkStatus,feedLabel;
    private LinearLayout content, navigation;
    private String tab = "Home";
    private TextView preview, previewStatus;
    private LinearLayout previewBox;
    private final Handler timer = new Handler(Looper.getMainLooper());
    private boolean resumed,rotationScheduled;
    private final Runnable rotatePreview = new Runnable() {
        public void run() {
            rotationScheduled=false;
            List<Integer> queue = activeQueue();
            if (display && queue.size() > 1) {
                game = RotationQueue.next(queue, game);
                refreshPreview();
            }
            scheduleRotation();
        }
    };
    private int brightness, game;
    private boolean display;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        prefs = getSharedPreferences("demo-controls", MODE_PRIVATE);
        link = getSharedPreferences("device-link", MODE_PRIVATE);
        if (!prefs.contains("favorites")) {
            prefs.edit().putStringSet("favorites", new HashSet<>(Collections.singleton(prefs.getString("team","PHI")))).apply();
        }
        if (prefs.getString("mode","One game").equals("Favorite team") || prefs.getString("mode","One game").equals("Favorite teams")) prefs.edit().putString("mode","Selected teams").apply();
        if(!prefs.getBoolean("liveMode",false)) prefs.edit().putBoolean("liveMode",true).putString("mode","Selected teams").apply();
        brightness = prefs.getInt("brightness", 30);
        game = -1;
        display = prefs.getBoolean("display", true);
        if (state != null) tab = state.getString("tab", "Home");
        LinearLayout root = column(); root.setBackgroundColor(BG);
        root.setOnApplyWindowInsetsListener((v, insets) -> {
            v.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(),
                insets.getSystemWindowInsetRight(), insets.getSystemWindowInsetBottom());
            return insets;
        });
        ScrollView scroll = new ScrollView(this); scroll.setFillViewport(true);
        content = column(); content.setPadding(dp(20), dp(24), dp(20), dp(24));
        scroll.addView(content);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        navigation = new LinearLayout(this); navigation.setPadding(dp(4),dp(4),dp(4),dp(4));
        root.addView(navigation); setContentView(root); root.requestApplyInsets(); render();
    }
    @Override protected void onSaveInstanceState(Bundle out) {
        super.onSaveInstanceState(out); out.putString("tab", tab);
    }
    @Override protected void onResume() { super.onResume(); resumed=true; scheduleRotation(); timer.post(pollDevice); }
    @Override protected void onPause() { resumed=false; rotationScheduled=false; timer.removeCallbacks(rotatePreview); timer.removeCallbacks(pollDevice); super.onPause(); }
    @Override protected void onDestroy() { network.shutdownNow(); super.onDestroy(); }
    private Set<String> favorites() { return new HashSet<>(prefs.getStringSet("favorites",Collections.singleton("PHI"))); }
    private List<Integer> activeQueue() {
        String mode = prefs.getString("mode","One game");
        List<Integer> queue = new ArrayList<>();
        if(mode.equals("Selected teams")) {
            Set<String> selected=favorites(); List<Integer> matches=RotationQueue.favorites(MATCHUPS,selected);
            int best=4; for(int i:matches) best=Math.min(best,gameTier(i));
            for(int i:matches) {
                if(gameTier(i)!=best) continue;
                if(best!=1) { queue.add(i); continue; }
                for(String team:MATCHUPS[i]) {
                    if(!selected.contains(team)) continue;
                    boolean earlier=false;
                    for(int j:matches) if(gameTier(j)==1 && Arrays.asList(MATCHUPS[j]).contains(team) && STARTS[j]<STARTS[i]) earlier=true;
                    if(!earlier) { queue.add(i); break; }
                }
            }
        } else if (mode.equals("Rotate games")) {
            Set<String> ids=prefs.getStringSet("eventIds",Collections.emptySet());
            for (int i=0;i<GAMES.length;i++) if(ids.contains(IDS[i])) queue.add(i);
        } else { int selected=Arrays.asList(IDS).indexOf(prefs.getString("eventId","")); if(selected>=0) queue.add(selected); }
        return queue;
    }
    private int gameTier(int i) {
        if(STATUSES[i].equals("STATUS_POSTPONED") || STATUSES[i].equals("STATUS_CANCELED")) return 3;
        return STATES[i].equals("in")?0:STATES[i].equals("pre")?1:2;
    }
    private void scheduleRotation() {
        timer.removeCallbacks(rotatePreview);
        rotationScheduled=false;
        if (resumed && tab.equals("Home") && display && activeQueue().size()>1) {
            int seconds = Integer.parseInt(prefs.getString("interval","10 seconds").split(" ")[0]);
            timer.postDelayed(rotatePreview, seconds*1000L);
            rotationScheduled=true;
        }
    }
    private int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }
    private LinearLayout column() { LinearLayout l = new LinearLayout(this); l.setOrientation(1); return l; }
    private TextView text(String s, int size, int color) {
        TextView t = new TextView(this); t.setText(s); t.setTextSize(size); t.setTextColor(color);
        t.setPadding(0, dp(6), 0, dp(6)); return t;
    }
    private GradientDrawable background(int color) {
        GradientDrawable d = new GradientDrawable(); d.setColor(color); d.setCornerRadius(dp(18)); return d;
    }
    private LinearLayout card(String title) {
        LinearLayout c = column(); c.setPadding(dp(18), dp(12), dp(18), dp(16)); c.setBackground(background(CARD));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1,-2); lp.setMargins(0,dp(16),0,0);
        content.addView(c,lp); TextView h = text(title,18,WHITE); h.setTypeface(null,Typeface.BOLD); c.addView(h); return c;
    }
    private Button button(String label, Runnable action) {
        Button b = new Button(this); b.setText(label); b.setAllCaps(false); b.setMinHeight(dp(48));
        b.setOnClickListener(v -> action.run()); return b;
    }
    private void render() {
        content.removeAllViews(); navigation.removeAllViews(); preview = null; previewBox = null;
        content.addView(text("MATRIX REMOTE",12,ACCENT));
        TextView heading = text(tab.equals("Home") ? "Your game. Your display." : tab,28,WHITE);
        heading.setTypeface(null,Typeface.BOLD); content.addView(heading);
        feedLabel=text(feedMessage,13,MUTED); content.addView(feedLabel);
        linkStatus=text(connectionMessage,13,ACCENT); content.addView(linkStatus);
        switch (tab) { case "Games": games(); break; case "Appearance": appearance(); break;
            case "Settings": settings(); break; default: home(); }
        for (String name : new String[]{"Home","Games","Appearance","Settings"}) {
            Button b = button(name, () -> { tab = name; render(); }); b.setTextSize(11);
            b.setPadding(0,0,0,0); b.setTextColor(name.equals(tab) ? ACCENT : MUTED);
            navigation.addView(b,new LinearLayout.LayoutParams(0,dp(56),1));
        }
        scheduleRotation();
    }
    private void home() {
        LinearLayout c = card("Scoreboard preview");
        previewBox = column(); previewBox.setPadding(dp(10),dp(12),dp(10),dp(12));
        previewBox.setBackground(background(Color.BLACK)); c.addView(previewBox);
        previewStatus = text("",13,MUTED); c.addView(previewStatus); refreshPreview();
        c.addView(button("Choose a game", () -> { tab="Games"; render(); }));
        c.addView(button("Refresh from scoreboard",()->contactDevice(false,null,null,false)));
        LinearLayout controls = card("Display controls");
        Switch power = new Switch(this); power.setText("Display on"); power.setTextColor(WHITE);
        power.setMinHeight(dp(48)); power.setChecked(display); controls.addView(power);
        power.setOnCheckedChangeListener((b,on) -> { display=on; prefs.edit().putBoolean("display",on).apply(); refreshPreview(); scheduleRotation(); });
        TextView level = text("Brightness · " + brightness + "%",16,WHITE); controls.addView(level);
        SeekBar seek = new SeekBar(this); seek.setMax(100); seek.setProgress(brightness);
        seek.setContentDescription("Display brightness"); controls.addView(seek);
        seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onProgressChanged(SeekBar s,int value,boolean user) {
                brightness=value; level.setText("Brightness · "+value+"%"); refreshPreview();
            }
            public void onStartTrackingTouch(SeekBar s) {}
            public void onStopTrackingTouch(SeekBar s) { prefs.edit().putInt("brightness",brightness).apply(); }
        });
        controls.addView(text("Edits stay on this phone until you tap Send to scoreboard. A successful reply confirms the ESP32 saved them.",13,MUTED));
        controls.addView(button("Send to scoreboard",()->contactDevice(true,null,null)));
    }
    private void refreshPreview() {
        if (previewBox==null) return;
        List<Integer> queue = activeQueue();
        if (!queue.isEmpty() && !queue.contains(game)) game=queue.get(0);
        String layout=prefs.getString("layout","Classic");
        previewBox.removeAllViews();
        if (display && brightness>0 && !queue.isEmpty() && (layout.equals("Team Spotlight") || layout.equals("Dynamic"))) {
            TextView label=text(feedStale?"STALE DATA":STATES[game].equals("in")?"LIVE GAME":STATES[game].equals("post")?"FINAL":"UPCOMING",11,MUTED); label.setGravity(Gravity.CENTER); previewBox.addView(label);
            LinearLayout row=new LinearLayout(this);
            for (int side=0;side<2;side++) {
                LinearLayout team=column(); team.setGravity(Gravity.CENTER); team.setPadding(dp(8),dp(12),dp(8),dp(12));
                GradientDrawable border=new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,new int[]{0xFF182735,0xFF090E16});
                border.setCornerRadius(dp(12)); border.setStroke(dp(3),COLORS[game][side]); team.setBackground(border);
                LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,1); lp.setMargins(dp(3),0,dp(3),0); row.addView(team,lp);
                ImageView logo=new ImageView(this); logo.setContentDescription(MATCHUPS[game][side]+" logo"); logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
                try (InputStream stream=getAssets().open("logos/"+MATCHUPS[game][side].toLowerCase(Locale.ROOT)+".png")) { logo.setImageDrawable(Drawable.createFromStream(stream,null)); }
                catch (java.io.IOException ignored) { /* Team abbreviation remains visible if an asset is unavailable. */ }
                team.addView(logo,new LinearLayout.LayoutParams(dp(64),dp(64)));
                TextView name=text(MATCHUPS[game][side],18,WHITE); name.setTypeface(null,Typeface.BOLD); team.addView(name);
                TextView score=text(POINTS[game][side],38,WHITE); score.setTypeface(Typeface.MONOSPACE,Typeface.BOLD); team.addView(score);
            }
            previewBox.addView(row);
            TextView clock=text(CLOCKS[game],14,ACCENT); clock.setGravity(Gravity.CENTER); previewBox.addView(clock);
        } else {
            preview=text(!display ? "DISPLAY OFF" : brightness==0 ? "BRIGHTNESS 0%" : queue.isEmpty() ?
                (GAMES.length==0 ? "WAITING FOR NFL DATA" : prefs.getString("mode","").equals("Selected teams") ? "NO MATCHING GAMES\nIN NEXT 14 DAYS" : "NO GAMES SELECTED") :
                GAMES[game]+"\n"+SCORES[game]+(layout.equals("Compact") ? "" : "\n"+CLOCKS[game]),24,ACCENT);
            preview.setGravity(Gravity.CENTER); preview.setTypeface(Typeface.MONOSPACE); preview.setPadding(0,dp(24),0,dp(24)); previewBox.addView(preview);
        }
        previewBox.setAlpha(display ? .35f + .65f*brightness/100f : .5f);
        previewStatus.setText((feedStale?"STALE · ":"")+"Phone preview · "+layout+ (queue.size()>1 ? "\nRotating "+queue.size()+" games · "+prefs.getString("interval","10 seconds") : ""));
    }
    private void games() {
        LinearLayout c = card("What should play?");
        select(c,new String[]{"One game","Selected teams","Rotate games"},"mode","One game");
        TextView selected=text("",15,WHITE); c.addView(selected); updateFavoritesLabel(selected);
        c.addView(button("Choose teams",()-> {
            Set<String> draft=favorites(); boolean[] checked=new boolean[TEAMS.length];
            for(int i=0;i<TEAMS.length;i++) checked[i]=draft.contains(TEAMS[i]);
            new android.app.AlertDialog.Builder(this).setTitle("Selected teams")
                .setMultiChoiceItems(TEAMS,checked,(dialog,index,on)->{if(on) draft.add(TEAMS[index]); else draft.remove(TEAMS[index]);})
                .setNegativeButton("Cancel",null).setPositiveButton("Save & rotate",(dialog,which)->{
                    prefs.edit().putStringSet("favorites",draft).putString("mode","Selected teams").apply(); render();
                }).show();
        }));
        c.addView(text("Live selected-team games take priority. Otherwise, see each team's next matchup within 14 days. A matchup appears once even if both teams are selected teams. Tap Send on Home to apply changes.",13,MUTED));
        LinearLayout list = card("NFL schedule · kickoff times ET");
        list.addView(button("Refresh games",()->contactDevice(false,null,null,false)));
        if(GAMES.length==0) list.addView(text("No schedule loaded. Connect to your scoreboard in Settings.",15,MUTED));
        for(int i=0;i<GAMES.length;i++) {
            final int index=i;
            list.addView(button((IDS[i].equals(prefs.getString("eventId","")) ? "✓ " : "")+GAMES[i]+"   "+SCORES[i]+"\n"+CLOCKS[i], () -> {
                game=index; prefs.edit().putString("eventId",IDS[index]).putString("mode","One game").apply(); render();
            }));
            CheckBox rotate = new CheckBox(this); rotate.setText("Include in rotation"); rotate.setTextColor(MUTED);
            rotate.setChecked(prefs.getStringSet("eventIds",Collections.emptySet()).contains(IDS[i]));
            rotate.setOnCheckedChangeListener((b,on)->{
                Set<String> ids=new HashSet<>(prefs.getStringSet("eventIds",Collections.emptySet()));
                if(on) ids.add(IDS[index]); else ids.remove(IDS[index]); prefs.edit().putStringSet("eventIds",ids).apply();
            }); list.addView(rotate);
        }
        list.addView(text("Rotation checkboxes apply to Rotate games mode. Selected teams mode uses your team selections. Open Home to watch the preview rotate.",13,MUTED));
    }
    private void updateFavoritesLabel(TextView label) {
        List<String> names=new ArrayList<>(); for(String team:TEAMS) if(favorites().contains(team)) names.add(team);
        label.setText(names.isEmpty() ? "No teams selected" : "Selected · "+String.join(", ",names));
    }
    private void select(LinearLayout parent,String[] choices,String key,String fallback) {
        Spinner spinner=new Spinner(this);
        ArrayAdapter<String> adapter=new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,choices);
        spinner.setAdapter(adapter); String saved=prefs.getString(key,fallback);
        for(int i=0;i<choices.length;i++) if(choices[i].equals(saved)) spinner.setSelection(i);
        parent.addView(spinner,new LinearLayout.LayoutParams(-1,dp(52)));
        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            public void onItemSelected(AdapterView<?> p,View v,int position,long id) { prefs.edit().putString(key,choices[position]).apply(); }
            public void onNothingSelected(AdapterView<?> p) {}
        });
    }
    private void appearance() {
        LinearLayout c=card("Make it yours"); c.addView(text("Scoreboard layout",16,WHITE));
        select(c,LAYOUTS,"layout","Classic");
        c.addView(text("Dynamic cycles spin swipe, right swipe, and falling blocks on the LED panel between matchups.",13,MUTED));
        c.addView(text("Rotate games every",16,WHITE));
        select(c,new String[]{"10 seconds","20 seconds","30 seconds","60 seconds"},"interval","10 seconds");
        c.addView(text("Send settings from Home to apply this appearance on your scoreboard.",13,MUTED));
        c.addView(button("See layout preview",()->{tab="Home";render();}));
        scoreCelebrations();
    }
    private void scoreCelebrations() {
        LinearLayout section=card("Score Celebrations");
        int mask=prefs.getInt("scoreEffects",ALL_SCORE_EFFECTS);
        section.addView(text(Integer.bitCount(mask)+" of "+SCORE_EFFECTS.length+" selected",14,ACCENT));
        section.addView(button("Choose animations",this::chooseScoreEffects));
        TextView status=text("",14,MUTED);
        Button test=button("Play test on scoreboard",()->playScoreTest(status));
        test.setEnabled(mask!=0);
        section.addView(test);
        section.addView(status);
        section.addView(text("Each test plays the next checked animation. Send settings from Home to apply this selection to live scoring in Dynamic Mode.",13,MUTED));
        LinearLayout opponent=card("Opponent Score Reactions");
        int opponentMask=prefs.getInt("opponentEffects",ALL_SCORE_EFFECTS);
        opponent.addView(text(Integer.bitCount(opponentMask)+" of "+OPPONENT_EFFECTS.length+" selected",14,ACCENT));
        opponent.addView(button("Choose opponent animations",this::chooseOpponentEffects));
        TextView opponentStatus=text("",14,MUTED);
        Button opponentTest=button("Test opponent score",()->{
            if(busy) return;
            int selected=-1, enabled=prefs.getInt("opponentEffects",ALL_SCORE_EFFECTS);
            for(int offset=0;offset<OPPONENT_EFFECTS.length;offset++) {
                int candidate=(nextOpponentTest+offset)%OPPONENT_EFFECTS.length;
                if((enabled&(1<<candidate))!=0) { selected=candidate; break; }
            }
            if(selected<0) return;
            final int effect=selected;
            String host=link.getString("host",""), key=link.getString("key","");
            if(host.isEmpty()) { opponentStatus.setText("Pair your scoreboard in Settings first."); return; }
            busy=true; opponentStatus.setText("Sending opponent test…");
            network.execute(()->{
                String message; boolean started=false;
                try { DeviceApi.playOpponentTest(host,key,effect); started=true; message="Playing "+OPPONENT_EFFECTS[effect]; }
                catch(Exception e) { message=e.getMessage()==null?"Could not reach the scoreboard":e.getMessage(); }
                final String result=message; final boolean accepted=started;
                runOnUiThread(()->{ if(!isDestroyed()) {busy=false; if(accepted) nextOpponentTest=(effect+1)%OPPONENT_EFFECTS.length; opponentStatus.setText(result);} });
            });
        });
        opponentTest.setEnabled(opponentMask!=0); opponent.addView(opponentTest); opponent.addView(opponentStatus);
        opponent.addView(text("Tests cycle through checked reactions. Send settings from Home to apply them to live scores.",13,MUTED));
    }
    private void chooseOpponentEffects() {
        int[] draft={prefs.getInt("opponentEffects",ALL_SCORE_EFFECTS)};
        boolean[] checked=new boolean[OPPONENT_EFFECTS.length];
        for(int i=0;i<checked.length;i++) checked[i]=(draft[0]&(1<<i))!=0;
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Opponent animations")
            .setMultiChoiceItems(OPPONENT_EFFECTS,checked,(d,index,on)->{if(on) draft[0]|=1<<index; else draft[0]&=~(1<<index);})
            .setNegativeButton("Cancel",null).setPositiveButton("Save",(d,which)->{prefs.edit().putInt("opponentEffects",draft[0]).apply(); render();}).create();
        LinearLayout controls=new LinearLayout(this);
        controls.addView(button("Select all",()->setScoreChecks(dialog,checked,draft,true)));
        controls.addView(button("Clear all",()->setScoreChecks(dialog,checked,draft,false)));
        dialog.setCustomTitle(controls); dialog.show();
    }
    private void chooseScoreEffects() {
        int[] draft={prefs.getInt("scoreEffects",ALL_SCORE_EFFECTS)};
        boolean[] checked=new boolean[SCORE_EFFECTS.length];
        for(int i=0;i<checked.length;i++) checked[i]=(draft[0]&(1<<i))!=0;
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Score animations")
            .setMultiChoiceItems(SCORE_EFFECTS,checked,(d,index,on)->{ if(on) draft[0]|=1<<index; else draft[0]&=~(1<<index); })
            .setNegativeButton("Cancel",null).setPositiveButton("Save",(d,which)->{
                prefs.edit().putInt("scoreEffects",draft[0]).apply(); render();
            }).create();
        LinearLayout controls=new LinearLayout(this);
        controls.addView(button("Select all",()->setScoreChecks(dialog,checked,draft,true)));
        controls.addView(button("Clear all",()->setScoreChecks(dialog,checked,draft,false)));
        dialog.setCustomTitle(controls);
        dialog.show();
    }
    private void setScoreChecks(android.app.AlertDialog dialog,boolean[] checked,int[] draft,boolean selected) {
        draft[0]=selected?ALL_SCORE_EFFECTS:0;
        Arrays.fill(checked,selected);
        for(int i=0;i<checked.length;i++) dialog.getListView().setItemChecked(i,selected);
    }
    private void playScoreTest(TextView status) {
        if(busy) { status.setText("Wait for the current request to finish."); return; }
        int mask=prefs.getInt("scoreEffects",ALL_SCORE_EFFECTS), selected=-1;
        for(int offset=0;offset<SCORE_EFFECTS.length;offset++) {
            int candidate=(nextScoreTest+offset)%SCORE_EFFECTS.length;
            if((mask&(1<<candidate))!=0) { selected=candidate; break; }
        }
        if(selected<0) return;
        String host=link.getString("host",""), key=link.getString("key","");
        if(host.isEmpty()) { status.setText("Pair your scoreboard in Settings first."); return; }
        final int effect=selected;
        busy=true; status.setText("Sending test…");
        network.execute(()->{
            String message;
            boolean started=false;
            try { DeviceApi.playScoreTest(host,key,effect); started=true; message="Playing "+SCORE_EFFECTS[effect]; }
            catch(Exception error) { message=error.getMessage(); if(message==null) message="Could not reach the scoreboard."; }
            final String result=message; final boolean accepted=started;
            runOnUiThread(()->{
                if(isDestroyed()) return;
                busy=false;
                if(accepted) nextScoreTest=(effect+1)%SCORE_EFFECTS.length;
                status.setText(result);
            });
        });
    }
    private void settings() {
        LinearLayout c=card("Scoreboard connection");
        c.addView(button("Set up scoreboard Wi-Fi",this::showWifiSetup));
        c.addView(text("Use the same home Wi-Fi as your scoreboard. Enter its IP address and pairing key, then read its settings before sending changes.",15,WHITE));
        EditText host=new EditText(this); host.setSingleLine(true); host.setHint("Scoreboard IP, e.g. 192.168.1.50"); host.setTextColor(WHITE); host.setText(link.getString("host","")); c.addView(host);
        EditText key=new EditText(this); key.setSingleLine(true); key.setHint("Pairing key"); key.setTextColor(WHITE);
        key.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
        key.setText(link.getString("key","")); c.addView(key);
        c.addView(button("Connect / read scoreboard",()->contactDevice(false,host.getText().toString().trim(),key.getText().toString().trim())));
        c.addView(button("Send current settings",()->contactDevice(true,null,null)));
        LinearLayout autonomy=card("Runs without your phone");
        autonomy.addView(text("The ESP32 fetches NFL data every 15 seconds during selected live games and every 5 minutes between games. Failed updates retain the last data with a stale label. Kickoff times are Eastern. Connect / read scoreboard replaces local edits with device settings; Refresh updates scores only.",15,WHITE));
        c=card("Phone preferences");
        c.addView(button("Reset phone preferences",()-> new android.app.AlertDialog.Builder(this)
            .setTitle("Reset phone preferences?").setMessage("Only local drafts will be reset. Device settings and pairing are kept.")
            .setNegativeButton("Cancel",null).setPositiveButton("Reset",(d,w)->{
                prefs.edit().clear().putString("mode","Selected teams").putBoolean("liveMode",true).apply(); brightness=8;game=-1;display=false;render();
            }).show()));
    }
    private EditText setupField(String hint, boolean secret) {
        EditText field=new EditText(this);
        field.setSingleLine(true);
        field.setHint(hint);
        field.setSaveEnabled(false);
        if(secret) field.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
        return field;
    }
    private void openWifiSettings() {
        startActivity(new android.content.Intent(android.provider.Settings.ACTION_WIFI_SETTINGS));
    }
    private void showWifiSetup() {
        ScrollView scroll=new ScrollView(this);
        LinearLayout form=column(); form.setPadding(dp(20),0,dp(20),dp(12)); scroll.addView(form);
        TextView instructions=text("Enter the setup code supplied with the scoreboard. It is also the password for its temporary Wi-Fi.",15,WHITE);
        form.addView(instructions);
        EditText code=setupField("16-character setup code",true); form.addView(code);
        code.setText(link.getString("key",""));
        TextView ap=text("Setup network: Matrix-Setup-…",14,ACCENT); form.addView(ap);
        Runnable updateNetwork=()->{
            String value=code.getText().toString().trim().toLowerCase(Locale.ROOT);
            ap.setText("Setup network: Matrix-Setup-"+(value.matches("[0-9a-f]{16}")?value.substring(12):"…"));
        };
        code.addTextChangedListener(new android.text.TextWatcher() {
            public void beforeTextChanged(CharSequence value,int start,int count,int after) {}
            public void onTextChanged(CharSequence value,int start,int before,int count) { updateNetwork.run(); }
            public void afterTextChanged(android.text.Editable value) {}
        });
        updateNetwork.run();
        form.addView(button("Open Android Wi-Fi settings",this::openWifiSettings));
        form.addView(text("Join the setup network, choose Stay connected if prompted, then return here. Enter the home network your scoreboard should join. It must support 2.4 GHz.",14,MUTED));
        EditText ssid=setupField("Home Wi-Fi name",false), password=setupField("Home Wi-Fi password",true);
        form.addView(ssid); form.addView(password);
        TextView status=text("",14,ACCENT); form.addView(status);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Set up Wi-Fi").setView(scroll).setNegativeButton("Close",null).create();
        Button send=button("Send Wi-Fi details",()->{}); form.addView(send);
        send.setOnClickListener(view->{
            if(busy) return;
            String key=code.getText().toString().trim().toLowerCase(Locale.ROOT);
            String name=ssid.getText().toString(), pass=password.getText().toString();
            if(!key.matches("[0-9a-f]{16}") || name.isEmpty() || name.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>32) {
                status.setText("Enter a valid setup code and home Wi-Fi name."); return;
            }
            int passBytes=pass.getBytes(java.nio.charset.StandardCharsets.UTF_8).length;
            if(passBytes!=0 && (passBytes<8 || passBytes>63)) { status.setText("Use 8–63 bytes for a Wi-Fi password, or leave it blank for an open network."); return; }
            busy=true; send.setEnabled(false); status.setText("Sending Wi-Fi details…");
            android.net.ConnectivityManager manager=getSystemService(android.net.ConnectivityManager.class);
            network.execute(()->{
                String failure=null;
                try { DeviceApi.provision(manager,key,name,pass); }
                catch(Exception error) { failure=error.getMessage(); if(failure==null) failure="Setup connection failed"; }
                final String result=failure;
                runOnUiThread(()->{
                    if(isDestroyed()) return;
                    busy=false;
                    if(!dialog.isShowing()) return;
                    if(result!=null) { status.setText(result); send.setEnabled(true); return; }
                    password.setText("");
                    dialog.dismiss();
                    showWifiFinish(key);
                });
            });
        });
        dialog.show();
    }
    private void showWifiFinish(String key) {
        LinearLayout form=column(); form.setPadding(dp(20),0,dp(20),dp(12));
        form.addView(text("Wi-Fi details were sent. Rejoin your home Wi-Fi, then tap Find scoreboard. If the setup network stays available, check the password and try setup again.",15,WHITE));
        form.addView(button("Open Android Wi-Fi settings",this::openWifiSettings));
        EditText address=setupField("Scoreboard IP (optional)",false); form.addView(address);
        form.addView(text("Leave the IP blank to use the scoreboard’s local name. If your router blocks local names, enter the IP shown in its connected-device list.",13,MUTED));
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Connect on home Wi-Fi").setView(form).setNegativeButton("Close",null).create();
        form.addView(button("Find scoreboard",()->{
            String host=address.getText().toString().trim();
            dialog.dismiss();
            contactDevice(false,host.isEmpty()?"matrix-scoreboard.local":host,key);
        }));
        dialog.show();
    }
    private void contactDevice(boolean send,String requestedHost,String requestedKey) {
        contactDevice(send,requestedHost,requestedKey,true);
    }
    private void contactDevice(boolean send,String requestedHost,String requestedKey,boolean readSettings) {
        if(busy) return;
        final String host=requestedHost==null?link.getString("host",""):requestedHost;
        final String key=requestedKey==null?link.getString("key",""):requestedKey;
        try { DeviceApi.validateHost(host); } catch(Exception e) { connectionMessage=e.getMessage(); linkStatus.setText(connectionMessage); return; }
        final Map<String,String> values=send ? new LinkedHashMap<>() : null;
        if(send) {
            values.put("on",display?"1":"0"); values.put("brightness",String.valueOf(brightness)); values.put("eventId",prefs.getString("eventId",""));
            String appearance=prefs.getString("layout","Classic"), rotation=prefs.getString("mode","One game");
            values.put("layout",String.valueOf(Math.max(0,Arrays.asList(LAYOUTS).indexOf(appearance))));
            values.put("scoreEffects",String.valueOf(prefs.getInt("scoreEffects",ALL_SCORE_EFFECTS)));
            values.put("opponentEffects",String.valueOf(prefs.getInt("opponentEffects",ALL_SCORE_EFFECTS)));
            values.put("mode",rotation.equals("Selected teams")?"1":rotation.equals("Rotate games")?"2":"0");
            values.put("interval",prefs.getString("interval","10 seconds").split(" ")[0]);
            values.put("eventIds",String.join(",",new TreeSet<>(prefs.getStringSet("eventIds",Collections.emptySet())))); values.put("favorites",String.join(",",new TreeSet<>(favorites())));
        }
        busy=true; connectionMessage=send?"Sending settings…":"Reading scoreboard…"; linkStatus.setText(connectionMessage);
        network.execute(()->{
            try {
                JSONObject state=DeviceApi.request(host,key,values);
                runOnUiThread(()->{
                    if(isDestroyed()) return;
                    busy=false;
                    try {
                        readFeed(state);
                        if(!send && readSettings) readDeviceSettings(state);
                        link.edit().putString("host",host).putString("key",key).apply();
                        connectionMessage=(send?"Settings saved on ESP32":readSettings?"Settings read from ESP32":"Scores refreshed from ESP32")+" · "+host+"\nLast reply: "+new java.text.SimpleDateFormat("HH:mm:ss",Locale.getDefault()).format(new Date());
                    } catch(Exception e) { connectionMessage="Invalid settings response; not applied"; }
                    if(!send && !readSettings && tab.equals("Home")) { linkStatus.setText(connectionMessage); refreshPreview(); if(!rotationScheduled) scheduleRotation(); }
                    else render();
                });
            } catch(Exception e) {
                runOnUiThread(()->{if(isDestroyed()) return; busy=false; feedStale=true; feedMessage="STALE · Cannot reach scoreboard; showing last received data"; connectionMessage="Not confirmed · "+e.getMessage()+"\nCheck Wi-Fi, power and IP. Local edits are kept."; render();});
            }
        });
    }
    private void readDeviceSettings(JSONObject state) throws Exception {
        int b=state.getInt("brightness"),l=state.getInt("layout"),m=state.getInt("mode"),t=state.getInt("interval");
        boolean on=state.getBoolean("on"); String fav=state.getString("favorites"),id=state.getString("eventId"),ids=state.getString("eventIds");
        if(b<0||b>100||l<0||l>=LAYOUTS.length||m<0||m>2||!(t==10||t==20||t==30||t==60)||!id.matches("[0-9]{0,20}")) throw new IllegalArgumentException();
        Set<String> selected=new HashSet<>(), selectedGames=new HashSet<>();
        if(!fav.isEmpty()) for(String team:fav.split(",")) { if(!Arrays.asList(TEAMS).contains(team)) throw new IllegalArgumentException(); selected.add(team); }
        if(!ids.isEmpty()) for(String value:ids.split(",")) { if(!value.matches("[0-9]{1,20}")) throw new IllegalArgumentException(); selectedGames.add(value); }
        brightness=b; display=on;
        prefs.edit().putInt("brightness",b).putBoolean("display",on)
            .putString("layout",LAYOUTS[l]).putString("mode",new String[]{"One game","Selected teams","Rotate games"}[m])
            .putString("interval",t+" seconds").putStringSet("favorites",selected).putString("eventId",id).putStringSet("eventIds",selectedGames)
            .putInt("scoreEffects",state.optInt("scoreEffects",prefs.getInt("scoreEffects",ALL_SCORE_EFFECTS)) & ALL_SCORE_EFFECTS)
            .putInt("opponentEffects",state.optInt("opponentEffects",prefs.getInt("opponentEffects",ALL_SCORE_EFFECTS)) & ALL_SCORE_EFFECTS).apply();
        game=Arrays.asList(IDS).indexOf(state.optString("currentId",id));
    }
    private void readFeed(JSONObject state) throws Exception {
        org.json.JSONArray events=state.getJSONArray("events"); int n=events.length();
        if(n>64 || state.getBoolean("sample")) throw new IllegalArgumentException();
        String[] names=new String[n],scores=new String[n],details=new String[n],ids=new String[n],states=new String[n],statuses=new String[n];
        String[][] matchups=new String[n][2],points=new String[n][2]; int[][] colors=new int[n][2]; long[] starts=new long[n];
        Set<String> unique=new HashSet<>();
        for(int i=0;i<n;i++) {
            JSONObject row=events.getJSONObject(i); ids[i]=row.getString("id");
            if(!ids[i].matches("[0-9]{1,20}") || !unique.add(ids[i])) throw new IllegalArgumentException();
            matchups[i]=new String[]{row.getString("away"),row.getString("home")};
            for(String team:matchups[i]) if(!Arrays.asList(TEAMS).contains(team)) throw new IllegalArgumentException();
            points[i]=new String[]{row.getString("awayScore"),row.getString("homeScore")};
            for(String score:points[i]) if(!score.matches("[0-9]{1,3}|-")) throw new IllegalArgumentException();
            colors[i]=new int[]{0xFF000000|row.getInt("awayColor"),0xFF000000|row.getInt("homeColor")};
            for(int side=0;side<2;side++) {
                if(matchups[i][side].equals("PIT")) colors[i][side]=0xFFFFFFFF;
                if(matchups[i][side].equals("HOU")) colors[i][side]=0xFF4276CC;
            }
            states[i]=row.getString("state"); statuses[i]=row.getString("status"); starts[i]=row.getLong("starts");
            if(!Arrays.asList("pre","in","post").contains(states[i])) throw new IllegalArgumentException();
            names[i]=matchups[i][0]+" vs "+matchups[i][1]; scores[i]=points[i][0]+"  —  "+points[i][1]; details[i]=row.getString("detail");
        }
        String current=game>=0&&game<IDS.length?IDS[game]:"";
        long updated=state.getLong("updated"); boolean stale=state.getBoolean("stale"); int seconds=state.getInt("pollSeconds");
        GAMES=names; SCORES=scores; CLOCKS=details; IDS=ids; STATES=states; STATUSES=statuses; MATCHUPS=matchups; POINTS=points; COLORS=colors; STARTS=starts;
        game=Arrays.asList(IDS).indexOf(current); feedUpdated=updated; feedStale=stale; pollSeconds=seconds; lastReadElapsed=android.os.SystemClock.elapsedRealtime();
        String time=updated>0?new java.text.SimpleDateFormat("h:mm:ss a",Locale.getDefault()).format(new Date(updated*1000)):"never";
        feedMessage=(stale?"STALE · ":"NFL · ")+"Feed updated "+time+" · ESPN\n"+(state.optString("feedError","").isEmpty()?"Device checks every "+seconds+" seconds":state.optString("feedError"));
        if(feedLabel!=null) feedLabel.setText(feedMessage);
    }
}
