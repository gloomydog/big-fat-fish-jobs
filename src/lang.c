// 言葉: 元の文はすべて日本語で書き、画面に出す所で tr() が訳に置き換える。訳の無い文は、そのまま出る
#include "game.h"
static const char*const L[][3]={ /* 日本語 (引く鍵)、英語、中国語 */
 /* 題と、いろいろな画面 */
 {"大肥魚のお仕事","The Big Fat Fish's Odd Jobs","大肥鱼的杂活"},
 {"はじめる","Start","开始游戏"},{"稽古","Practice","练习"},{"装備","Equipment","装备"},{"設定","Settings","设置"},{"おわる","Quit","退出"},{"言語: 日本語","Language: English","语言: 简体中文"},
 {"やさしい","Easy","简单"},{"ノーマル","Normal","普通"},{"ハード","Hard","困难"},{"インフェルノ","Inferno","炼狱"},
 {"三段階を通して","All three phases","完整三阶段"},{"第一段階だけ","Phase 1 only","仅第一阶段"},{"第二段階だけ","Phase 2 only","仅第二阶段"},{"第三段階だけ","Phase 3 only","仅第三阶段"},{"技を選んで受ける","Choose one move","选择招式练习"},{"戻る","Back","返回"},
 {"再起","Revive","复苏"},{"着地で雷を返す","Land to return the lightning","落地时反击雷电"},{"稽古中","Practising","练习中"},{"%s とどめ","%s: Finish","%s 终结"},
 {"つづける","Resume","继续"},{"はじめからやり直す","Start over","重新开始"},{"題へ戻る","Back to title","返回标题"},{"技を選び直す","Choose another move","重新选择招式"},
 {"最初の相手からやり直す","Retry from the first foe","从第一个对手重来"},{"この相手からやり直す","Retry this foe","重新挑战这个对手"},
 {"← %s →","← %s →","← %s →"},{"ハードの4人抜き。倒しても体力と水は戻らない","All four on Hard. Health and water never refill","困难难度四连战。击败对手后体力和水不恢复"},{"4人を順に倒す。倒すたびに体力と水が戻る","Beat all four in a row. Each win refills health and water","依次击败四名对手。每次获胜后体力和水恢复"},{"最速 %u:%02u","Best %u:%02u","最快 %u:%02u"},
 {"一時停止","Pause","暂停"},{"黄の光: 弾く   危と赤い軌跡: 弾けない技が多い","Yellow: parry   危 or red: mostly unparryable","黄光: 弹反   危与红色轨迹: 多数无法弹反"},
 {"突き → 敵へ向かって回避で「見切り」","Thrust → dodge towards the foe","突刺 → 向敌人闪避即可「看破」"},{"払い → 跳んで、空中で攻撃して「踏みつけ」","Sweep → jump, then attack in the air","横扫 → 跳起，在空中攻击「踩踏」"},{"抱擁 → 離れるか、どちらかへ回避","Grab → back away, or dodge any way","擒抱 → 拉开距离，或向任意方向闪避"},{"危はどれも、当たる寸前に回避すると相手が怯む","危: a last-moment dodge staggers the foe","凡是危招，命中前一刻闪避都能令对手踉跄"},
 {"稽古の相手","Practise against","练习对手"},{"%s 戻る","%s: Back","%s 返回"},{"%s 題へ","%s: Title","%s 返回标题"},
 {"服","Outfit","服装"},{"武器","Weapon","武器"},{"盾","Shield","盾牌"},{"頭","Head","头饰"},
 {"しゃもじ","Rice Paddle","饭勺"},{"トライデント","Trident","三叉戟"},{"盥","Washtub","水盆"},{"鯨の盾","Whale Shield","鲸之盾"},{"ヘッドドレス","Headdress","女仆头饰"},{"銀のおひつ","Silver Rice Tub","银饭桶"},{"鯨の兜","Whale Helm","鲸之盔"},{"%sの衣装","%s's Outfit","%s的服装"},{"メイド服","Maid Outfit","女仆装"},
 {"%s を手に入れた","You got: %s","获得了 %s"},{"題の「装備」で身に着けられる","Wear it from Equipment on the title screen","可在标题画面的「装备」中穿戴"},
 {"攻撃力 +%d%%   被ダメージ -%d%%","Attack +%d%%   Taken -%d%%","攻击力 +%d%%   受到伤害 -%d%%"},{"見た目だけが変わる","Changes looks only","仅改变外观"},{"攻撃力 +10%","Attack +10%","攻击力 +10%"},{"はじめから持っている","Yours from the start","初始拥有"},{"受けるダメージ -5%","Damage taken -5%","受到伤害 -5%"},{"はじめから着けている","Worn from the start","初始佩戴"},{"攻撃力 +5%  受けるダメージ -5%","Attack +5%  Taken -5%","攻击力 +5%  受到伤害 -5%"},
 {"本編で%sを倒すと手に入る","Beat %s in the main game","在正篇中击败%s后获得"},{"%sをクリアすると手に入る","Clear %s to get it","通关%s难度后获得"},{"まだ持っていない","Not yours yet","尚未获得"},
 {"%s を倒した","%s is defeated","击败了 %s"},{"次の相手  %d / 4","Next foe  %d / 4","下一个对手  %d / 4"},{"体力も水も、そのまま","Health and water stay as they are","体力和水保持不变"},{"体力と水が、すべて戻った","Health and water fully restored","体力和水已全部恢复"},
 {"稽古 ― 受ける技を選ぶ ―","Practice - choose a move","练习 ― 选择招式 ―"},{"段階 一: 黄  二: 青  三: 橙   早い・遅いも表示する","Phase 1: yellow  2: blue  3: orange","阶段 一: 黄  二: 蓝  三: 橙   会显示过早・过晚"},
 {"難易度","Difficulty","难度"},{"効果音の音量","Effects volume","音效音量"},{"音の種類","Sound style","音效类型"},{"曲の音量","Music volume","音乐音量"},{"全画面","Full screen","全屏"},{"画面の揺れ","Screen shake","画面震动"},{"割り当てを変える","Controls","按键设置"},{"軽量モード","Light mode","轻量模式"},
 {"標準","Standard","标准"},{"重厚","Heavy","厚重"},{"電子","Electronic","电子"},{"はい","Yes","是"},{"いいえ","No","否"},{"あり","On","开"},{"なし","Off","关"},{"あり (30fps)","On (30fps)","开 (30fps)"},{"なし (60fps)","Off (60fps)","关 (60fps)"},
 {"割り当て","Controls","按键设置"},{"キー","Key","键盘"},{"ボタン","Button","手柄"},{"攻撃・とどめ","Attack / finish","攻击・终结"},{"矢印の配置に戻す","Reset to arrow keys","恢复方向键布局"},{"WASDの配置に戻す","Reset to WASD","恢复 WASD 布局"},{"押す…","Press...","请按键…"},
 {"ジャンプ","Jump","跳跃"},{"銛で攻撃","Attack","攻击"},{"弾く (長押しで盥の守り)","Parry (hold: guard)","弹反 (长按: 防御)"},{"回避・見切り","Dodge","闪避・看破"},{"盥の水を飲む","Drink water (heal)","喝水恢复"},{"潮の技","Tide skill","潮之技"},{"左へ","Left","向左"},{"右へ","Right","向右"},{"上","Up","上"},{"下","Down","下"},
 {"弾く %s","Parry %s","弹反 %s"},{"攻撃 %s","Attack %s","攻击 %s"},{"回避 %s","Dodge %s","闪避 %s"},{"跳ぶ %s","Jump %s","跳跃 %s"},{"飲む %s","Drink %s","喝水 %s"},
 {"沈","SUNK","沉"},{"潮に沈んだ","Lost beneath the tide","沉入了潮水"},{"再起する (4人を通して一度だけ)","Revive (once in the whole run)","复苏 (四连战中仅一次)"},{"再起する (この戦いで一度だけ)","Revive (once in this fight)","复苏 (本场战斗仅一次)"},
 {"潮、満ちる","HIGH TIDE","潮满"},{"%s   %u:%02u   弾き %d   被弾 %d","%s   %u:%02u   Parries %d   Hits taken %d","%s   %u:%02u   弹反 %d   受击 %d"},
 {"称号: 明鏡止水","Rank: Still Water","称号: 心如止水"},{"称号: 銀盤の達人","Rank: Master of the Washtub","称号: 银盆达人"},{"称号: 書庫のおそうじ係","Rank: Library Cleaner","称号: 书库清洁员"},{"称号: びしょ濡れ","Rank: Soaking Wet","称号: 落汤鱼"},
 /* 戦いの途中に出る字 */
 {"撃ち落とした","Shot down","击落"},{"弾いた","Parried","弹反"},{"見切り","Seen through","看破"},{"見事な回避","Perfect dodge","完美闪避"},{"跳び越えた","Jumped over","跳过"},
 {"体幹が崩れた","Posture broken","架势崩溃"},{"雷を盥に受けた","Lightning caught","用水盆接住雷电"},{"早い","Too early","过早"},{"遅い","Too late","过晚"},{"踏みつけ","Stomp","踩踏"},{"水がない","No water","没有水了"},{"潮が足りない","Not enough tide","潮力不足"},{"感電","Shocked","触电"},{"雷返し","Lightning returned","雷电反击"},{"雷","ZAP","雷"},
 /* 人物 */
 {"ディープシーク","DeepSeek","DeepSeek"},{"クロード","Claude","Claude"},{"ジェミニ","Gemini","Gemini"},{"グロック","Grok","Grok"},
 {"花書の令嬢 クロード","Claude, Lady of Blossoms","花书千金 Claude"},{"双星の猫 ジェミニ","Gemini, Twin-Star Cat","双星之猫 Gemini"},{"白竜の賢者 GPT","GPT, White Dragon Sage","白龙贤者 GPT"},{"黒冠の女王 グロック","Grok, Black Crown Queen","黑冠女王 Grok"},
 /* 台詞。ディープシークは、どの言葉でも「鯨鯨...」とだけ言う */
 
 {"大肥魚、書庫では静かにお願いします","Big fat fish, please be quiet in the library.","大肥鱼，书库里请保持安静。"},{"もうすこし遊んであげます","I'll play with you a little longer.","再陪你玩一会儿吧。"},{"本気を出しますね","I'm going to get serious now.","我要认真了哦。"},{"大肥魚、成長しましたね","Big fat fish, how you've grown.","大肥鱼，你成长了呢。"},
 {"大肥魚、暇なら遊ぼう","Hey, big fat fish. If you're free, let's play.","大肥鱼，有空的话来玩吧。"},{"すこし、早くするよ","I'll speed up a little.","我要稍微快一点咯。"},{"ついて来られるかな","Think you can keep up?","你跟得上吗？"},{"また今度遊ぼう","Let's play again some time.","下次再一起玩吧。"},
 {"大肥魚、なにか用ですか？","Big fat fish, do you need something?","大肥鱼，有什么事吗？"},{"これならどうですか","Then how about this?","那这样如何？"},{"アウ..アウ..","Au.. au..","嗷呜..嗷呜.."},{"アゥ..","Au..","嗷.."},
 {"大肥魚、いい度胸じゃない","Big fat fish, you've got some nerve.","大肥鱼，胆子不小嘛。"},{"すこし、本気だすわ。","I'll get a little serious.","我要稍微认真一点了。"},{"許さない","I won't forgive you.","不可原谅。"},{"大肥魚...なかなかやるわね...","Big fat fish... you're pretty good...","大肥鱼...还挺能干的嘛..."},
 /* クロードの技 */
 {"二連の礼","Double Curtsy","二连之礼"},{"円舞五連","Fivefold Waltz","圆舞五连"},{"焦らしの一太刀","Teasing Slash","迟疑一刀"},{"危・貫く陽光","危 Piercing Sunlight","危・贯穿阳光"},{"危・裾払い","危 Hem Sweep","危・裙摆横扫"},{"跳び退き陽弾","Backstep Sunshot","后跃阳弹"},{"疾走の礼剣","Dashing Salute","疾驰礼剑"},{"頁の刃","Page Blades","书页之刃"},{"花陣","Flower Circle","花阵"},{"剣気三閃","Triple Sword Wave","剑气三闪"},{"危・抱擁の書","危 Embracing Tome","危・拥抱之书"},{"舞い、貫く","Dance and Pierce","起舞，贯穿"},{"舞い、払う","Dance and Sweep","起舞，横扫"},{"陽雷","Sun Lightning","阳雷"},{"落陽","Setting Sun","落阳"},{"花隠れ","Hidden in Bloom","花隐"},{"千弁万華","Thousand Petals","千瓣万华"},
 {"星詠みの頁","Stargazer's Page","占星之页"},{"円月","Full Moon","圆月"},{"横滑りの礼","Sidestep Curtsy","侧滑之礼"},{"頁の扇","Page Fan","书页之扇"},{"三重の波紋","Triple Ripple","三重波纹"},{"危・二段貫き","危 Double Pierce","危・二段贯穿"},{"花の雨","Rain of Flowers","花之雨"},{"灼ける日輪","Scorching Sun","灼热日轮"},{"花炎の連鎖","Flame Petal Chain","花炎连锁"},{"落陽円舞","Sunset Waltz","落阳圆舞"},{"天つ頁","Heavenly Pages","天之书页"},{"燕返し","Swallow Cut","燕返"},{"双剣・乱れ舞","Twin Wild Dance","双剑・乱舞"},{"双剣・独楽","Twin Spinning Top","双剑・陀螺"},{"天墜","Skyfall","天坠"},{"双剣・瞬き","Twin Blink","双剑・瞬闪"},{"双剣・影渡り","Twin Shadowstep","双剑・渡影"},{"六花の分身","Six-Petal Doubles","六花分身"},
 /* ジェミニの技 */
 {"振りの並び","Swing Sequence","连续挥击"},{"猫の爪","Cat Claws","猫爪"},{"五つ裂き","Fivefold Rend","五重撕裂"},{"香箱の構え","Loaf Stance","揣手之势"},{"危・影縫い","危 Shadow Stitch","危・缝影"},{"危・猫の足払い","危 Cat Leg Sweep","危・猫之扫腿"},{"跳び退き星投げ","Backstep Star Toss","后跃掷星"},{"疾走の爪","Dashing Claw","疾驰之爪"},{"横跳び三連","Triple Sidehop","横跳三连"},{"跳びかかり","Pounce","飞扑"},{"危・二段影縫い","危 Double Stitch","危・二段缝影"},{"四つ影","Four Shadows","四重影"},{"鞠跳び","Bouncing Ball","绣球跳"},{"乱れ爪・十二連","Twelve Wild Claws","乱爪・十二连"},{"双子座の分身","Gemini Doubles","双子座分身"},{"独楽爪","Spinning Claws","陀螺爪"},{"九つの命","Nine Lives","九条命"},{"跳ね猫の舞","Leaping Cat Dance","跃猫之舞"},{"星飾りの光柱","Star Pillars","星饰光柱"},{"糸渡りの爪","Tightrope Claw","走丝之爪"},{"双子の挟み撃ち","Twin Pincer","双子夹击"},
 /* GPT の技 */
 {"白杖の二打","Staff Double Strike","白杖二击"},{"白刃四連","Fourfold Whiteblade","白刃四连"},{"焦らしの白刃","Teasing Whiteblade","迟疑白刃"},{"危・白刃の突き","危 White Thrust","危・白刃突刺"},{"危・竜尾の足払い","危 Dragontail Trip","危・龙尾扫腿"},{"竜尾の薙ぎ","Dragontail Swipe","龙尾横扫"},{"滑翔の白刃","Gliding Whiteblade","滑翔白刃"},{"白い魔法陣","White Magic Circle","白色魔法阵"},{"巨尾の三薙ぎ","Triple Great Tail","巨尾三扫"},{"白刃から竜尾","Blade to Tail","白刃接龙尾"},{"天つ光条","Heavenly Rays","天之光束"},{"竜尾・大独楽","Dragontail Top","龙尾・大陀螺"},{"竜の急降下","Dragon Dive","龙之俯冲"},{"白刃・乱れ舞","White Wild Dance","白刃・乱舞"},{"瞬く白刃","Blinking Whiteblade","瞬闪白刃"},{"白竜の召喚","Summon White Dragon","召唤白龙"},{"天を薙ぐ光刃","Sky-Reaping Light","横扫天际的光刃"},{"危・白竜の左腕","危 White Dragon Arm","危・白龙左臂"},{"天竜の咆哮","Sky Dragon's Roar","天龙咆哮"},{"危・竜の鉤爪","危 Dragon Talon","危・龙之钩爪"},{"危・鉤爪の二連","危 Double Talon","危・钩爪二连"},{"白刃から鉤爪","Blade to Talon","白刃接钩爪"},{"鉤爪落としから白刃","Talon to Blade","钩爪砸落接白刃"},
 /* グロックの技 */
 {"断頭の二振り","Twin Decapitation","断头二连"},{"大薙ぎ三連","Triple Great Cleave","大横扫三连"},{"女王の溜め斬り","Queen's Heavy Cut","女王蓄力斩"},{"危・斧頭の突き","危 Axehead Thrust","危・斧头突刺"},{"危・地を薙ぐ斧","危 Groundsweeper","危・扫地之斧"},{"跳び退き斧風","Backstep Axe Wind","后跃斧风"},{"突進の大斧","Charging Greataxe","突进巨斧"},{"大車輪","Great Wheel","大车轮"},{"兜割り","Helm Splitter","劈盔"},{"地響き","Earthshaker","地鸣"},{"斧風三閃","Triple Axe Wind","斧风三闪"},{"危・二段地薙ぎ","危 Double Sweep","危・二段扫地"},{"大斧の投げ輪","Greataxe Throw","巨斧回旋掷"},{"車輪からの兜割り","Wheel to Splitter","车轮接劈盔"},{"薙ぎ、地を払う","Cleave and Sweep","横斩，扫地"},{"黒い旋風","Black Whirlwind","黑色旋风"},{"投げ輪から旋風","Throw to Whirlwind","回旋掷接旋风"},{"竜巻","Tornado","龙卷"},{"黒翼の断頭","Blackwing Guillotine","黑翼断头"},{"三連兜割り","Triple Splitter","三连劈盔"},{"処刑の舞","Execution Dance","处刑之舞"},{"滅びの斧風","Axe Wind of Ruin","毁灭斧风"},{"黒翼の大薙ぎ","Blackwing Reaper","黑翼大横扫"},
 /* 端末に出す説明 */
 {"大肥魚のお仕事\n  --scale N     ウィンドウ倍率 (1-8)\n  --fullscreen  全画面\n  --window      ウィンドウ表示\n  --x11         WaylandでもX11 (XWayland) で表示\n  --mute        音なし\n",
  "The Big Fat Fish's Odd Jobs\n  --scale N     window scale (1-8)\n  --fullscreen  full screen\n  --window      windowed\n  --x11         use X11 (XWayland) even on Wayland\n  --mute        no sound\n",
  "大肥鱼的杂活\n  --scale N     窗口倍率 (1-8)\n  --fullscreen  全屏\n  --window      窗口模式\n  --x11         在 Wayland 下也用 X11 (XWayland) 显示\n  --mute        静音\n"},
};
#define HN 1024 /* 2のべき。文の数の2倍より多く */
_Static_assert(LEN(L)*2<=HN,"表が足りない");
static u32 hash(const char*s){u32 h=2166136261u;for(;*s;s++)h=(h^(u8)*s)*16777619u;return h^h>>15;}
const char*tr(const char*s){
  static u16 t[HN];static int made;if(!made){made=1;for(int i=0;i<(int)LEN(L);i++){u32 h=hash(L[i][0]);while(t[h&(HN-1)])h++;t[h&(HN-1)]=(u16)(i+1);}}
  const int k=sv.lang==LANG_JA?0:sv.lang==LANG_ZH?2:1;if(!k)return s;
  const u8*q=(const u8*)s;while(*q&&*q<128)q++;if(!*q)return s; // 英数字だけなら引くまでもない
  for(u32 h=hash(s);t[h&(HN-1)];h++){const char*const*r=L[t[h&(HN-1)]-1];if(!strcmp(r[0],s))return r[k];}
  return s;}
