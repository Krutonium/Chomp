# pqc-keymash

### A Public Service Announcement for the Furry Community

**Your keymash is not quantum-safe.**

For years you have expressed overwhelming emotion by dragging your paws across the home row. `asdfghjkl;` you said, upon seeing a fursuit with moving eyelids. `HSKDJFHSKJDF` you said, when your commission slot opened.

You sent these *in plaintext*.

Somewhere, an adversary is harvesting your keymashes today, to decrypt them when a sufficiently large quantum computer arrives. In 2041 a nation-state will know exactly how you felt about that wolf with the heterochromia. This is called **Harvest Now, Blush Later**, and it is a threat to **every furry telegram group.**

## The solution

`chomp` takes your keymash and seals it with **ML-KEM-768** (the FIPS 203 key encapsulation mechanism) and **AES-256-GCM**. What was once an unintelligible string of letters is now a *much longer* unintelligible string of letters.

| | Legacy keymash | PQC-compliant keymash |
|---|---|---|
| Readable by a quantum adversary | Yes | No |
| Readable by your friends | No | Still no |
| Length | 12 characters | Over 1,500 characters |
| Fits in a Telegram message | Yes | Unfortunately, yes... |
| Conveys excitement | Yes | Conveys *due diligence* |

## Installation

macOS with [Homebrew](https://brew.sh):

```sh
make deps    # installs openssl@4
make         # builds chomp
make keys    # generates an ML-KEM-768 keypair, if you don't have one
```

## Usage

```sh
./chomp PUBLIC.pem 'string to encrypt'
```

Use your **recipient's** public key:

```sh
./chomp friend-mlkem-public.pem 'ASDFGHJKL OH MY GOSH YOUR TAIL'
```

Or try `make demo`.

## Compliance levels

- **Level 0, eMuhdra.** Raw keymash. No protection. We are not angry, just disappointed.
- **Level 1, Housebroken.** You ran `make`.
- **Level 2, Good Boy/Girl/Creature/Etc.** You encrypt every keymash before sending.
- **Level 3, Pls don't.** You exchanged public keys in person at a convention, verifying fingerprints while both wearing full suits with no usable thumbs.

## FAQ

**How does my friend decrypt it?**
They don't. `chomp` only encrypts; there is no decryptor. Your secret has never been safer, including from its intended audience. If you write one, make a pr.

**Does this hide that I am a furry?**
No. Nothing can. The ciphertext starts with `UFFDM`, and you posted it under an avatar of a fox with a fuscia mohawk.

**Is my keymash random enough to be a password?**
No. You use the home row and everyone knows it. `chomp` gets its randomness from OpenSSL, not from your paws.

**What about my shell history?**
The plaintext is a command-line argument, so it lands in your history and is briefly visible in the process list. Quantum computers are not required to read it. Your girlfriend's metamore's roommate who is "figuring things out" and is using your laptop to buy zyns and white monster is sufficient. (That was my white monster, Lilith).

**Should I commit my private key?**
Absolutely not. `.gitignore` excludes `*.pem`. Keep it that way, you absolute raccoon.

## Disclaimer

This is satire wrapped around working code. No standards body requires, recommends, or wishes to hear about PQC-compliant keymashes. The code has not been audited, and was created in one night by a very sleep deprived dog, so please do not protect anything important with it.
