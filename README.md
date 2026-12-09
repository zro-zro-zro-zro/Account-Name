# Account Name

A VISE plugin that shows your Ignition account's name in the game, in place of "Player".

larp and Darner give the game one offline user, and they name it "Player". The game shows that name in the bottom
right corner, beside the account picker ("ACCOUNT PICKER [E]  PLAYER"). With this plugin, it shows the name of the
account you play with in Ignition (Settings > Accounts), the one whose saves the game uses.

Switch accounts in Ignition, before you start the game. The account picker's key in the game doesn't switch them.

## Install

The easiest way is Ignition's Mods tab: find **Account Name** and press Install.

By hand: download `account-name.asi` from [Releases](../../releases) and put it in VISE's `plugins` folder, beside
larp.exe (`bin\plugins\`) or darner.exe (`darner\plugins\`). It needs [VISE](https://github.com/letilav0/VISE) and
Ignition, which starts the game with the account's name in `IGNITION_ACCOUNT_NAME`. Without that variable, the plugin
changes nothing.

## How it works

larp and Darner answer the game's gamertag question from a fixed table of methods. The plugin finds that table in
the running program by the name it carries ("user gamertag") and puts its own method in place of the one that
answers "Player". A name longer than the game has room for gets cut at the end.

## Building

Run `build.cmd`. It needs the Visual Studio C++ tools and makes `out\account-name.asi`.

## Credits

- Made by zro, for [Ignition](https://github.com/zro-zro-zro-zro/Ignition).
- [larp](https://github.com/gamingwithhomie/larp) and [Darner](https://github.com/tyr0nsur/Darner), whose user
  module this plugin reads.
- [VISE](https://github.com/letilav0/VISE), the mod loader, by Letilav. The plugin declares the few parts of VISE's
  C ABI it needs (MIT).

## License

[MIT](LICENSE).
