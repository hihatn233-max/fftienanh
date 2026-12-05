import urllib.request
import re
import sys

# Danh sách nguồn public chứa IPA Free Fire đã decrypt
# (Mấy nguồn này thay đổi liên tục, tao để nhiều cái để nó tự thử)
SOURCES = [
    "https://api.decrypt.day/v1/apps?bundle_id=com.dts.freefireth",
    "https://raw.githubusercontent.com/iosgods/ipa/main/ff.txt",
    "https://armconverter.com/api/download/ff"
]

def get_link():
    for url in SOURCES:
        try:
            print(f"[*] Thu cao tu: {url}")
            req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
            with urllib.request.urlopen(req, timeout=10) as r:
                text = r.read().decode('utf-8', errors='ignore')
                # Tim bat ky link .ipa nao trong response
                match = re.search(r'https?://[^\s"\'<>]+\.ipa', text)
                if match:
                    return match.group(0)
        except Exception as e:
            print(f"[!] Loi o {url}: {e}")
    return None

if __name__ == "__main__":
    link = get_link()
    if link:
        print(f"[+] Tim thay link: {link}")
        with open("ipa_url.txt", "w") as f:
            f.write(link)
    else:
        print("[-] Deo tim thay link nao. Phai co file IPA goc.")
        sys.exit(1)
