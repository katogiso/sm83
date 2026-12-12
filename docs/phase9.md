# Phase 9 SDL2表示

SDL2開発環境（Ubuntuのlibsdl2-devなど）とC++17を使用する。初期表示640×576、論理解像度160×144。矢印で方向、ZでA、XでB、右ShiftでSelect、EnterでStart、Spaceで一時停止、停止時のNで1フレーム、Escで終了。フォーカス喪失時は押下を解除する。

`make test-display` でSDLダミー出力、BMPの寸法と4色、入力イベントを確認した。さらに `SDL_VIDEODRIVER=x11 build/test_display` でも合格した。Waylandは未検証。実行環境では開発ヘッダをbuild/sdlにローカル展開した。
