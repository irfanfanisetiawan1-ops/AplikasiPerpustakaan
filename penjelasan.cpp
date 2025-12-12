#include <iostream>   // std::cin, std::cout, std::cerr
#include <fstream>    // std::ifstream, std::ofstream untuk operasi file
#include <iomanip>    // manipulators: setw, left, dll (format output tabel)
#include <string>     // std::string untuk menyimpan teks
#include <ctime>      // time_t, struct tm, time(), mktime(), localtime()
#include <cstdlib>    // srand, rand, atoi, atof, system, dll
#include <cstdio>     // C-style IO: sprintf, sscanf (parsing/format string)
#include <cctype>     // karakter util: tolower, isdigit
#include <vector>     // std::vector untuk koleksi dinamis
#include <algorithm>  // sort, transform, remove_if, etc.
#include <numeric>    // iota (mengisi vektor dengan 0..n-1)
using namespace std;  // memudahkan penulisan nama dari std:: (catatan: untuk proyek besar lebih baik hindari using namespace std;)


// ============================
// Konstanta kapasitas statis
// ============================
#define max_buku 1000         // kapasitas maksimal array books
#define max_member 1000       // kapasitas maksimal members
#define max_staff 50          // kapasitas maksimal staffs
#define max_peminjaman 2000   // kapasitas maksimal loans
#define max_admin 3           // kapasitas maksimal admins (desain program)

// Catatan: menggunakan array statis (C-style) memudahkan pemula,
// tapi membatasi ukuran dan membuat manajemen memori manual.
// Alternatif: gunakan std::vector untuk fleksibilitas.

// ============================
// Struktur data (model domain)
// ============================
struct buku {
    string id_buku;       // ID unik buku (contoh: "A1B2C3")
    string isbn;          // ISBN buku (string karena bisa ada leading zero)
    string judul;         // Judul buku
    string pengarang;     // Nama pengarang
    string penerbit;      // Nama penerbit
    int tahun_terbit;     // Tahun terbit (integer)
    int stok;             // Jumlah stok tersedia (integer)
};

struct member {
    string id_member;     // ID member (misal "M-0001") — akan diisi saat approval
    string nama;          // Nama lengkap member
    string username;      // Username untuk login
    string password;      // Password untuk login (saat ini disimpan plaintext — TIDAK AMAN)
    string tanggal_lahir; // Tanggal lahir format "dd/mm/yyyy"
    string email;         // Email member
    string alamat_rumah;  // Alamat rumah
    string status;        // Status akun ("Pending", "Active", dll)
};

struct staff {
    string id_staff;      // ID staff (misal "S-0001")
    string nama;          // Nama staff
    string username;      // Username staff
    string password;      // Password staff
    string email;         // Email staff
    string status;        // Status akun staff
};

struct admin {
    string id_admin;      // ID admin (misal "A-0001")
    string nama;          // Nama admin
    string username;      // Username admin
    string password;      // Password admin
    string status;        // Status admin
};

struct peminjaman {
    string id_peminjaman;   // ID peminjaman 6-digit atau sejenis
    string id_member;       // ID member yang meminjam (M-XXXX)
    string id_buku;         // ID buku yang dipinjam (id_buku)
    string tanggal_pinjam;  // tanggal pinjam "dd/mm/yyyy"
    string tanggal_kembali; // tanggal kembali / due date "dd/mm/yyyy"
    int status;             // status: 1=dipinjam, 0=kembali, 2=pending, 3=ditolak
    int denda;              // denda (integer, dalam Rupiah)
};

// ============================
// Array statis untuk menyimpan data di memory
// ============================
buku books[max_buku];
member members[max_member];
staff staffs[max_staff];
admin admins[max_admin];
peminjaman loans[max_peminjaman];

// ============================
// Indeks/ukuran saat ini untuk masing-masing array (jumlah elemen terisi)
// ============================
int xbuku = 0, xmember = 0, xstaff = 0, xpeminjaman = 0, xadmin = 0;

// ============================
// Helper: fungsi utilitas kecil
// ============================

// Fungsi: cek apakah string s diakhiri (endsWith) dengan suffix, case-insensitive
bool diakhiri_dengan_ci(const string &s, const string &suffix) {
    if (s.size() < suffix.size()) return false;            // jika s lebih pendek dari suffix => false
    size_t off = s.size() - suffix.size();                 // offset mulai suffix
    for (size_t i = 0; i < suffix.size(); ++i) {
        // bandingkan huruf per huruf tanpa memperhatikan kapital (tolower)
        if (tolower((unsigned char)s[off + i]) != tolower((unsigned char)suffix[i]) ) return false;
    }
    return true; // jika loop selesai => cocok
}

// Validasi email sederhana: harus berakhiran "@gmail.com" dan ada karakter sebelum '@'
bool email_valid_gmail(const string &email) {
    if (!diakhiri_dengan_ci(email, "@gmail.com")) return false; // domain harus @gmail.com
    size_t atpos = email.find('@');                            // cari posisi '@'
    if (atpos == string::npos) return false;                   // tidak ada '@'
    return atpos >= 1; // minimal 1 karakter sebelum '@'
}

// ============================
// Fungsi pembacaan/simpanan file (CSV sederhana)
// Format file: setiap baris menyimpan record dengan field dipisah koma
// Catatan: implementasinya sederhana (tidak mendukung quotes, koma di field, dll)
// ============================

// Simpan daftar buku ke file "Data Buku.txt" (overwrite)
void simpan_buku() {
    ofstream file("Data Buku.txt"); // buka file output (truncate)
    for (int i = 0; i < xbuku; i++) {
        // menulis field sesuai urutan: id,isbn,judul,pengarang,penerbit,tahun,stok
        file << books[i].id_buku << "," << books[i].isbn << "," << books[i].judul << "," << books[i].pengarang << "," << books[i].penerbit << "," << books[i].tahun_terbit << "," << books[i].stok << endl;
    }
    file.close();
}

// Membaca file "Data Buku.txt" ke array books (mengisi xbuku)
void menampilkan_buku() {
    ifstream file("Data Buku.txt");
    while (file.good() && xbuku < max_buku) {
        // Membaca sampai koma untuk field string kecuali tahun dan stok yang dibaca sebagai integer
        getline(file, books[xbuku].id_buku, ',');
        if (books[xbuku].id_buku.empty()) break; // jika baris kosong / EOF
        getline(file, books[xbuku].isbn, ',');
        getline(file, books[xbuku].judul, ',');
        getline(file, books[xbuku].pengarang, ',');
        getline(file, books[xbuku].penerbit, ',');
        file >> books[xbuku].tahun_terbit; // baca integer tahun
        file.ignore();                    // abaikan 1 char (seharusnya koma)
        file >> books[xbuku].stok;        // baca integer stok
        file.ignore();                    // abaikan newline
        xbuku++;                          // naikkan counter buku yang terisi
    }
    file.close();
}

// Simpan members ke file "Data Member.txt"
void simpan_members() {
    ofstream file("Data Member.txt");
    for (int i = 0; i < xmember; i++) {
        // format CSV: id_member,nama,username,password,tanggal_lahir,email,alamat,status
        file << members[i].id_member << "," << members[i].nama << "," << members[i].username << "," << members[i].password << "," << members[i].tanggal_lahir << "," << members[i].email << "," << members[i].alamat_rumah << "," << members[i].status << endl;
    }
    file.close();
}

// Utility: memisahkan baris CSV sederhana tanpa dukungan kutipan
void memisahkan_baris_dengan_koma(const string &line, vector<string> &out) {
    out.clear();
    string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') { out.push_back(cur); cur.clear(); } // pemisah koma
        else cur.push_back(line[i]); // tambahkan karakter ke field saat ini
    }
    out.push_back(cur); // tambahkan field terakhir
}

// Membaca file "Data Member.txt" ke array members (baris per baris)
void menampilkan_members() {
    ifstream file("Data Member.txt");
    string line;
    while (getline(file, line) && xmember < max_member) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // hapus CR jika ada (Windows)
        if (line.empty()) continue;
        vector<string> parts;
        memisahkan_baris_dengan_koma(line, parts); // split tanpa dukungan quotes
        if (parts.size() < 4) continue; // minimal field untuk login harus ada
        // isi struct member dari parts dengan pengecekan ukuran
        members[xmember].id_member = parts.size() > 0 ? parts[0] : "";
        members[xmember].nama = parts.size() > 1 ? parts[1] : "";
        members[xmember].username = parts.size() > 2 ? parts[2] : "";
        members[xmember].password = parts.size() > 3 ? parts[3] : "";
        members[xmember].tanggal_lahir = parts.size() > 4 ? parts[4] : "";
        members[xmember].email = parts.size() > 5 ? parts[5] : "";
        members[xmember].alamat_rumah = parts.size() > 6 ? parts[6] : "";
        members[xmember].status = parts.size() > 7 ? parts[7] : "Pending"; // default Pending
        xmember++;
    }
    file.close();
}

// Simpan staff ke file "Data Staff.txt"
void simpan_staff() {
    ofstream file("Data Staff.txt");
    for (int i = 0; i < xstaff; i++) {
        // id_staff,nama,username,password,email,status
        file << staffs[i].id_staff << "," << staffs[i].nama << "," << staffs[i].username << "," << staffs[i].password << "," << staffs[i].email << "," << staffs[i].status << endl;
    }
    file.close();
}

// Membaca file "Data Staff.txt" ke array staffs
void menampilkan_staffs() {
    ifstream file("Data Staff.txt");
    string line;
    while (getline(file, line) && xstaff < max_staff) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // hapus CR
        if (line.empty()) continue;
        vector<string> parts;
        memisahkan_baris_dengan_koma(line, parts); // split
        if (parts.size() < 4) continue;
        staffs[xstaff].id_staff = parts.size() > 0 ? parts[0] : "";
        staffs[xstaff].nama = parts.size() > 1 ? parts[1] : "";
        staffs[xstaff].username = parts.size() > 2 ? parts[2] : "";
        staffs[xstaff].password = parts.size() > 3 ? parts[3] : "";
        staffs[xstaff].email = parts.size() > 4 ? parts[4] : "";
        staffs[xstaff].status = parts.size() > 5 ? parts[5] : "Pending";
        xstaff++;
    }
    file.close();
}

// Simpan admins ke file "Data Admin.txt"
void simpan_admin() {
    ofstream file("Data Admin.txt");
    for (int i = 0; i < xadmin; i++) {
        // id_admin,nama,username,password,status
        file << admins[i].id_admin << "," << admins[i].nama << "," << admins[i].username << "," << admins[i].password << "," << admins[i].status << endl;
    }
    file.close();
}

// Membaca file "Data Admin.txt" ke array admins
void menampilkan_admin() {
    ifstream file("Data Admin.txt");
    while (file.good() && xadmin < max_admin) {
        getline(file, admins[xadmin].id_admin, ','); // baca sampai koma
        if (admins[xadmin].id_admin.empty() && file.peek()==EOF) break; // EOF
        getline(file, admins[xadmin].nama, ',');
        getline(file, admins[xadmin].username, ',');
        getline(file, admins[xadmin].password, ',');
        string sisa;
        getline(file, sisa); // baca sisa baris (status)
        if (!sisa.empty() && sisa.back() == '\r') sisa.pop_back();
        admins[xadmin].status = sisa.empty() ? "Pending" : sisa;
        xadmin++;
    }
    file.close();
}

// Simpan peminjaman ke file "Data Peminjaman.txt"
void simpan_peminjaman() {
    ofstream file("Data Peminjaman.txt");
    for (int i = 0; i < xpeminjaman; i++) {
        // id_peminjaman,id_member,id_buku,tanggal_pinjam,tanggal_kembali,status,denda
        file << loans[i].id_peminjaman << "," << loans[i].id_member << "," << loans[i].id_buku << "," << loans[i].tanggal_pinjam << "," << loans[i].tanggal_kembali << "," << loans[i].status << "," << loans[i].denda << endl;
    }
    file.close();
}

// Membaca file "Data Peminjaman.txt"
void menampilkan_peminjaman() {
    ifstream file("Data Peminjaman.txt");
    while (file.good() && xpeminjaman < max_peminjaman) {
        getline(file, loans[xpeminjaman].id_peminjaman, ',');
        if (loans[xpeminjaman].id_peminjaman.empty() && file.peek()==EOF) break;
        getline(file, loans[xpeminjaman].id_member, ',');
        getline(file, loans[xpeminjaman].id_buku, ',');
        getline(file, loans[xpeminjaman].tanggal_pinjam, ',');
        getline(file, loans[xpeminjaman].tanggal_kembali, ',');
        string statusStr;
        getline(file, statusStr, ',');
        loans[xpeminjaman].status = atoi(statusStr.c_str()); // konversi string->int
        file >> loans[xpeminjaman].denda; // baca integer denda
        file.ignore(); // abaikan newline
        xpeminjaman++;
    }
    file.close();
}

// ============================
// Fungsi tanggal & waktu
// ============================

// Cek tahun kabisat: true jika tahun kabisat
bool tahun_kabisat(int tahun) {
    return (tahun % 4 == 0 && (tahun % 100 != 0 || tahun % 400 == 0));
}

// Mengembalikan jumlah hari di bulan pada tahun tertentu
int tanggal_dalam_sebulan(int bulan, int tahun) {
    if (bulan == 1 || bulan == 3 || bulan == 5 || bulan == 7 || bulan == 8 || bulan == 10 || bulan == 12) return 31;
    if (bulan == 4 || bulan == 6 || bulan == 9 || bulan == 11) return 30;
    return tahun_kabisat(tahun) ? 29 : 28; // Februari
}

// Validasi tanggal: memastikan hari/bulan/tahun berada di rentang wajar
bool tanggal_pasti(int dino, int wulan, int taun) {
    if (taun < 0 || taun > 2100) return false; // validasi tahun (batas atas wajar)
    if (wulan < 1 || wulan > 12) return false; // bulan 1..12
    if (dino < 1 || dino > tanggal_dalam_sebulan(wulan, taun)) return false; // hari valid
    return true;
}

// Konversi string "dd/mm/yyyy" -> time_t (menggunakan mktime)
// Mengatur tm_hour = 12 agar tidak terpengaruh DST ketika terjadi perubahan hari
time_t tanggal_ke_waktu_custom(const string &date) {
    int dd=0, mm=0, yyyy=0;
    if (sscanf(date.c_str(), "%d/%d/%d", &dd, &mm, &yyyy) != 3) return (time_t)-1;  // parsing gagal
    if (!tanggal_pasti (dd, mm, yyyy)) return (time_t)-1; // tanggal tidak valid
    struct tm tm_date = {0}; // inisialisasi struct tm nol
    tm_date.tm_mday = dd;
    tm_date.tm_mon = mm - 1;        // tm_mon: 0-11
    tm_date.tm_year = yyyy - 1900;  // tm_year: tahun sejak 1900
    tm_date.tm_hour = 12;           // set siang agar aman terhadap DST
    tm_date.tm_min = 0;
    tm_date.tm_sec = 0;
    tm_date.tm_isdst = -1;          // biarkan mktime menentukan DST
    return mktime(&tm_date);        // kembalikan time_t (atau -1 saat error)
}

// Menghitung selisih hari antara dua tanggal string dd/mm/yyyy
int hari_diantara_custom(const string &d1, const string &d2) {
    time_t t1 = tanggal_ke_waktu_custom (d1);
    time_t t2 = tanggal_ke_waktu_custom (d2);
    if (t1 == (time_t)-1 || t2 == (time_t)-1) return 0; // jika salah format return 0 (pilihan desain)
    double diff = difftime(t2, t1); // selisih detik
    int days = (int)(diff / 86400.0); // konversi ke hari (1 hari = 86400 detik)
    return days;
}

// Hitung umur berdasarkan tanggal lahir dd/mm/yyyy dibandingkan tanggal saat ini
int hitung_umur_dari_tgl(const string &tgl) {
    int dd=0, mm=0, yyyy=0;
    if (sscanf(tgl.c_str(), "%d/%d/%d", &dd, &mm, &yyyy) != 3) return -1; // parse gagal
    if (!tanggal_pasti(dd, mm, yyyy)) return -1; // tanggal tidak valid

    time_t nowt = time(NULL);               // waktu sekarang (epoch)
    struct tm *now = localtime(&nowt);      // ubah ke struct tm
    int cy = now->tm_year + 1900;
    int cm = now->tm_mon + 1;
    int cd = now->tm_mday;

    if (yyyy > cy || (yyyy == cy && (mm > cm || (mm == cm && dd > cd)))) return -1; // tanggal di masa depan

    int age = cy - yyyy;
    if (cm < mm || (cm == mm && cd < dd)) age--; // belum ulang tahun tahun ini
    return age;
}

// ============================
// Fungsi cek username unik / sudah ada (existence check)
// ============================
bool member_username_keluar(const string &username) {
    for (int i = 0; i < xmember; i++) if (members[i].username == username) return true;
    return false;
}
bool staff_username_keluar(const string &username) {
    for (int i = 0; i < xstaff; i++) if (staffs[i].username == username) return true;
    return false;
}
bool admin_username_keluar(const string &username) {
    for (int i = 0; i < xadmin; i++) if (admins[i].username == username) return true;
    return false;
}

// ============================
// Fungsi pembuatan ID otomatis (A-, S-, M-)
// Mencari nomor terbesar yang ada, lalu menambah 1 untuk ID baru
// Format ID: awalan + 4 digit (mis. M-0001)
// ============================
string pembuatan_id_otomatis(const string &awalan) {
    int maxn = 0;
    if (awalan == "A-") {
        for (int i=0;i<xadmin;i++){
            string id = admins[i].id_admin;
            if (id.size() >= 3 && id.substr(0,2) == "A-") {
                int v = atoi(id.substr(2).c_str()); // ambil angka setelah 'A-'
                if (v > maxn) maxn = v;
            }
        }
    } else if (awalan == "S-") {
        for (int i=0;i<xstaff;i++){
            string id = staffs[i].id_staff;
            if (id.size() >= 3 && id.substr(0,2) == "S-") {
                int v = atoi(id.substr(2).c_str());
                if (v > maxn) maxn = v;
            }
        }
    } else if (awalan == "M-") {
        for (int i=0;i<xmember;i++){
            string id = members[i].id_member;
            if (id.size() >= 3 && id.substr(0,2) == "M-") {
                int v = atoi(id.substr(2).c_str());
                if (v > maxn) maxn = v;
            }
        }
    }
    int next = maxn + 1; // nomor berikutnya
    char max_digit[8];
    sprintf(max_digit, "%04d", next); // format 4 digit dengan leading zero
    return awalan + string(max_digit); // contoh: "M-0001"
}

// ============================
// Fungsi untuk menampilkan buku terurut menurut judul
// ============================
void tampil_buku_urut() {
    vector<int> idx(xbuku);
    iota(idx.begin(), idx.end(), 0); // isi idx dengan 0..xbuku-1
    // sort berdasarkan judul, case-insensitive
    sort(idx.begin(), idx.end(), [](int a, int b) {
        string A = books[a].judul, B = books[b].judul;
        transform(A.begin(), A.end(), A.begin(), ::tolower); // lowercase untuk perbandingan
        transform(B.begin(), B.end(), B.begin(), ::tolower);
        return A < B; // urut ascending
    });
    // tampil tabel header
    cout << left << setw(10) << "ID" << setw(15) << "ISBN" << setw(35) << "Judul" << setw(20) << "Pengarang"<< setw(10) << "Stok" << endl;
    
    for (int k = 0; k < (int)idx.size(); k++) {
        int i = idx[k];
        cout << left << setw(10) << books[i].id_buku << setw(15) << books[i].isbn << setw(35) << books[i].judul << setw(20) << books[i].pengarang << setw(10) << books[i].stok << endl;
    }
}

// ============================
// Fungsi pembuatan ID buku acak 6 karakter (A-Z0-9) harus unik
// ============================
string pembuatan_id_Buku() {
    static const char pool[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    while (true) {
        string id;
        for (int i = 0; i < 6; ++i) id.push_back(pool[rand() % (sizeof(pool)-1)]); // pilih random dari pool
        bool ok = true;
        for (int j = 0; j < xbuku; j++) if (books[j].id_buku == id) { ok = false; break; } // cek unik
        if (ok) return id; // jika unik kembalikan
    }
}

// ============================
// Fungsi CRUD buku (tambah, hapus)
// ============================

// Menambah buku baru (interaktif)
void tambah_buku() {
    if (xbuku >= max_buku) {
        cout << "Kapasitas buku penuh!\n";
        return;
    }
    buku &identitas_buku = books[xbuku]; // referensi ke slot berikutnya agar langsung mengisi array
    identitas_buku.id_buku = pembuatan_id_Buku(); // generate ID unik
    cout << "ISBN (13 digit): "; cin >> identitas_buku.isbn;
    cin.ignore(); // buang newline dari buffered cin sehingga getline bekerja
    cout << "Judul: "; getline(cin, identitas_buku.judul);
    cout << "Pengarang: "; getline(cin, identitas_buku.pengarang);
    cout << "Penerbit: "; getline(cin, identitas_buku.penerbit);
    cout << "Tahun Terbit: "; cin >> identitas_buku.tahun_terbit;
    cout << "Stok: "; cin >> identitas_buku.stok;
    xbuku++;            // increment jumlah buku terisi
    simpan_buku();      // simpan ke file setiap kali ada perubahan (agar persist)
    cout << "Data buku berhasil ditambahkan! ID Buku otomatis: " << identitas_buku.id_buku << "\n";
}

// Menghapus buku berdasarkan ID (interaktif)
void hapus_buku () {
    string id;
    cout << "Masukkan ID buku yang ingin dihapus: "; cin >> id;
    int index = -1;
    for (int i = 0; i < xbuku; i++) 
        if (books[i].id_buku == id) { index = i; break; }
    if (index == -1) {
        cout << "Buku tidak ditemukan!\n"; return;
    }
    // geser array ke kiri menimpa elemen yang dihapus
    for (int i = index; i < xbuku - 1; i++) books[i] = books[i+1];
    xbuku--;
    simpan_buku(); // update file setelah hapus
    cout << "Buku berhasil dihapus!\n";
}

// ============================
// Fungsi peminjaman
// ============================

// Cek apakah id peminjaman sudah ada
bool peminjaman_berdasarkan_id_yang_ada(const string &id) {
    for (int i = 0; i < xpeminjaman; i++) if (loans[i].id_peminjaman == id) return true;
    return false;
}

// Pembuatan ID peminjaman berbasis tanggal pinjam (usaha buat ID 6 digit unik)
// Jika parsing tanggal gagal, fallback ke random 6-digit
string pembuatan_id_peminjaman(const string &tanggal_pinjam) {
    int dd=0, mm=0, yyyy=0;
    if (sscanf(tanggal_pinjam.c_str(), "%d/%d/%d", &dd, &mm, &yyyy) != 3) {
        // fallback: buat random 6-digit sampai ketemu yang unik (maks 1000 percobaan)
        for (int percobaan=0; percobaan<1000; percobaan++) {
            int v = rand() % 900000 + 100000; // 100000..999999
            char buf[8]; sprintf(buf, "%06d", v);
            string id(buf);
            if (!peminjaman_berdasarkan_id_yang_ada(id)) return id;
        }
        return "000000"; // jika gagal, kembalikan "000000" (fallback buruk)
    }
    int yy = yyyy % 100;
    int base = dd * 10000 + mm * 100 + yy; // membentuk angka basis dari tanggal
    int wong_sing_nyilih = base;
    int percobaan = 0;
    while (percobaan < 1000000) {
        char buf[8]; sprintf(buf, "%06d", wong_sing_nyilih % 1000000); // format 6 digit
        string id(buf);
        if (!peminjaman_berdasarkan_id_yang_ada(id)) return id; // jika unik, kembalikan
        wong_sing_nyilih = (wong_sing_nyilih + 1) % 1000000; // coba id berikutnya
        percobaan++;
    }
    return "000000"; // fallback apabila gagal menemukan ID unik
}

// Konversi ke lowercase (helper)
string pengecilan_str_custom(const string &s) {
    string t; t.reserve(s.size());
    for (char c : s) t.push_back((char)tolower((unsigned char)c));
    return t;
}

// Cek apakah member aktif menurut id (mencari di array members)
bool member_aktif_custom(const string &id) {
    for (int i = 0; i < xpeminjaman; i++) {
        // fungsi ini tampak ada kode tak terpakai (loop di xpeminjaman) — ini kemungkinan bug/ketidaksengajaan.
    }
    for (int i = 0; i < xmember; i++) if (members[i].id_member == id) return (members[i].status == "Active");
    return false;
}

// Tampilkan daftar peminjaman untuk satu anggota (berdasarkan id)
void tampil_data_peminjaman(const string &id_anggota) {
    cout << "\n--- Daftar Peminjaman untuk ID Anggota: " << id_anggota << " ---\n";
    cout << left << setw(18) << "ID Peminjaman" << setw(12) << "ID Buku" << setw(14) << "Tgl Pinjam" << setw(14) << "Jatuh Tempo" << setw(12) << "Status" << setw(10) << "Denda" << endl;
    bool found = false;
    for (int i = 0; i < xpeminjaman; i++) {
        if (loans[i].id_member == id_anggota) {
            found = true;
            string statusText;
            if (loans[i].status == 1) statusText = "Dipinjam";
            else if (loans[i].status == 0) statusText = "Kembali";
            else if (loans[i].status == 2) statusText = "Pending";
            else if (loans[i].status == 3) statusText = "Ditolak";
            cout << left << setw(18) << loans[i].id_peminjaman << setw(12) << loans[i].id_buku << setw(14) << loans[i].tanggal_pinjam << setw(14) << loans[i].tanggal_kembali << setw(12) << statusText << "Rp " << loans[i].denda << endl;
        }
    }
    if (!found) cout << "Belum ada peminjaman yang terdaftar untuk anggota ini.\n";
    cout << "-----------------------------------------------\n";
}

// Interaktif hapus member berdasarkan ID
void hapus_member_by_id_interactive() {
    string id;
    cout << "Masukkan ID member yang ingin dihapus: "; cin >> id;
    int idx = -1;
    for (int i = 0; i < xmember; i++) if (members[i].id_member == id) { idx = i; break; }
    if (idx == -1) { cout << "Member tidak ditemukan.\n"; return; }
    cout << "Yakin hapus member " << members[idx].nama << " (ID: " << members[idx].id_member << ")? (y/n): ";
    char c; cin >> c;
    if (c == 'y' || c == 'Y') {
        for (int k = idx; k < xmember - 1; k++) members[k] = members[k+1]; // geser kiri
        xmember--;
        simpan_members();
        cout << "Member berhasil dihapus.\n";
    } else cout << "Batal menghapus member.\n";
}

// Interaktif hapus staff berdasarkan ID
void hapus_staff_by_id_interactive() {
    string id;
    cout << "Masukkan ID staff yang ingin dihapus: "; cin >> id;
    int idx = -1;
    for (int i = 0; i < xstaff; i++) if (staffs[i].id_staff == id) { idx = i; break; }
    if (idx == -1) { cout << "Staff tidak ditemukan.\n"; return; }
    cout << "Yakin hapus staff " << staffs[idx].nama << " (ID: " << staffs[idx].id_staff << ")? (y/n): ";
    char c; cin >> c;
    if (c == 'y' || c == 'Y') {
        for (int k = idx; k < xstaff - 1; k++) staffs[k] = staffs[k+1];
        xstaff--;
        simpan_staff();
        cout << "Staff berhasil dihapus.\n";
    } else cout << "Batal menghapus staff.\n";
}

// ============================
// Proses pengajuan peminjaman oleh member
// - mencari judul buku dengan substring (case-insensitive)
// - membuat record peminjaman untuk setiap qty yang diajukan (member dapat meminjam beberapa eksemplar dari buku yang sama)
// - status awal: Pending (2)
// ============================
void ajukan_peminjaman_member(const string &id_member) {
    if (xpeminjaman >= max_peminjaman) { cout << "Kapasitas peminjaman penuh.\n"; return; }
    int activeLoans = 0;
    for (int i = 0; i < xpeminjaman; i++) if (loans[i].id_member == id_member && loans[i].status == 1) activeLoans++;
    const int MEMBER_MAX_BORROW = 10; // batas maksimal peminjaman aktif per member
    if (activeLoans >= MEMBER_MAX_BORROW) { cout << "Anda sudah meminjam " << activeLoans << " buku aktif.\n"; return; }
    cin.ignore(); // buang newline tersisa
    cout << "Masukkan (sebagian) Judul buku yang dicari: ";
    string query; getline(cin, query);
    string qlow = pengecilan_str_custom(query); // lowercase
    vector<int> matches;
    for (int i = 0; i < xbuku; i++) {
        if (pengecilan_str_custom(books[i].judul).find(qlow) != string::npos) matches.push_back(i); // cari substring
    }
    if (matches.empty()) { cout << "Tidak ditemukan buku.\n"; return; }
    cout << "Hasil pencarian:\n";
    for (int k=0;k<(int)matches.size();k++) {
        int i = matches[k];
        cout << "[" << (k+1) << "] ID: " << books[i].id_buku << " | Judul: " << books[i].judul << " | Stok: " << books[i].stok << endl;
    }
    int pick = 1;
    if (matches.size() > 1) {
        cout << "Pilih nomor hasil (1.." << matches.size() << "): "; cin >> pick;
        if (pick < 1 || pick > (int)matches.size()) { cout << "Pilihan tidak valid.\n"; return; }
    } else cout << "Memilih hasil [1].\n";

    int indexBuku = matches[pick-1];
    if (books[indexBuku].stok <= 0) { cout << "Stok habis.\n"; return; }
    cout << "Jumlah yang ingin diajukan (1.."<<books[indexBuku].stok<<"): ";
    int qty; cin >> qty;
    if (qty <= 0 || qty > books[indexBuku].stok) { cout << "Jumlah tidak valid.\n"; return; }
    cin.ignore();

    // Input tanggal pinjam per komponen (hari, bulan, tahun) dengan validasi ulang
    int dd=0, mm=0, yyyy=0;
    while (true) {
        cout << "Tanggal Pinjam - Masukkan Hari : "; cin >> dd;
        cout << "Tanggal Pinjam - Masukkan Bulan : "; cin >> mm;
        cout << "Tanggal Pinjam - Masukkan Tahun :  "; cin >> yyyy;
        if (!tanggal_pasti(dd, mm, yyyy)) {
            cout << "Tanggal tidak valid (periksa hari/bulan/tahun atau tahun kabisat). Coba lagi.\n";
            continue;
        }
        break;
    }
    char buf_date[20];
    sprintf(buf_date, "%02d/%02d/%04d", dd, mm, yyyy);
    string tanggal_pinjam = string(buf_date);
    time_t t_pinjam = tanggal_ke_waktu_custom(tanggal_pinjam);
    if (t_pinjam == (time_t)-1) { cout << "Format tanggal pinjam salah atau tidak valid!\n"; return; }
    
    // tentukan due date default 7 hari setelah tanggal pinjam
    string tanggal_kembali_due;
    {
        time_t t_due = t_pinjam + 7*24*3600; // due date default 7 hari
        struct tm *tm_due = localtime(&t_due);
        char buf_due[20];
        sprintf(buf_due, "%02d/%02d/%04d", tm_due->tm_mday, tm_due->tm_mon + 1, tm_due->tm_year + 1900);
        tanggal_kembali_due = string(buf_due);
    }
   
    // buat record peminjaman sebanyak qty (satu record per eksemplar)
    for (int q = 0; q < qty; q++) {
        peminjaman ln;
        ln.id_peminjaman = pembuatan_id_peminjaman(tanggal_pinjam); // buat id unik
        ln.id_member = id_member;
        ln.id_buku = books[indexBuku].id_buku;
        ln.tanggal_pinjam = tanggal_pinjam;
        ln.tanggal_kembali = tanggal_kembali_due;
        ln.status = 2; // status Pending (menunggu persetujuan)
        ln.denda = 0;
        loans[xpeminjaman++] = ln; // simpan record peminjaman
    }
    simpan_peminjaman(); // simpan ke file
    cout << "Permintaan peminjaman dicatat sebagai Pending. Tunggu persetujuan staff.\n";
}

// ============================
// Staff memproses permintaan peminjaman (approve/deny)
// - menampilkan semua yang status == Pending (2)
// - bila approve: cek stok, kurangi stok, set status = Dipinjam (1)
// - bila tolak: set status = Ditolak (3)
// ============================
void staff_proses_permohonan_peminjaman() {
    cout << "\n=== Daftar Permintaan Peminjaman (Pending) ===\n";
    vector<int> idx;
    for (int i = 0; i < xpeminjaman; i++) if (loans[i].status == 2) idx.push_back(i); // kumpulkan index pending
    if (idx.empty()) { cout << "Tidak ada permintaan pending.\n"; return; }
    for (int k=0;k<(int)idx.size();k++) {
        int i = idx[k];
        cout << "[" << k << "] LoanID: " << loans[i].id_peminjaman << " | Member: " << loans[i].id_member
             << " | Buku: " << loans[i].id_buku << " | Tgl Pinjam: " << loans[i].tanggal_pinjam << "\n";
    }
    cout << "Pilih index permintaan (atau -1 batal): "; int pick; cin >> pick;
    if (pick < 0 || pick >= (int)idx.size()) { cout << "Batal/invalid.\n"; return; }
    int selLoanIdx = idx[pick];
    cout << "1=Setujui, 2=Tolak : "; int act; cin >> act;
    if (act == 1) {
        int bi = -1;
        for (int i=0;i<xbuku;i++) if (books[i].id_buku == loans[selLoanIdx].id_buku) { bi = i; break; } // cari index buku
        if (bi == -1) { cout << "Buku tidak ditemukan. Tolak.\n"; loans[selLoanIdx].status = 3; simpan_peminjaman(); return; }
        if (books[bi].stok <= 0) { cout << "Stok habis. Tolak.\n"; loans[selLoanIdx].status = 3; simpan_peminjaman(); return; }
        loans[selLoanIdx].status = 1; // setujui => status dipinjam
        books[bi].stok--; // kurangi stok
        simpan_peminjaman(); simpan_buku(); // simpan perubahan
        cout << "Permintaan disetujui. Stok dikurangi.\n";
    } else {
        loans[selLoanIdx].status = 3; // tolak
        simpan_peminjaman();
        cout << "Permintaan ditolak.\n";
    }
}

// ============================
// Proses pengembalian oleh member (interaktif)
// - tampilkan daftar peminjaman aktif
// - input LoanID yang dikembalikan
// - input tanggal pengembalian (validasi)
// - hitung denda (contoh Rp1000/hari telat)
// - set status = Kembali (0) dan tambah stok buku
// ============================
void member_kembalikan_buku(const string &id_anggota) {
    cout << "Daftar peminjaman aktif Anda:\n";
    vector<int> idx;
    for (int i=0;i<xpeminjaman;i++) if (loans[i].id_member==id_anggota && loans[i].status==1) {
        cout << loans[i].id_peminjaman << " | " << loans[i].id_buku << " | Due: " << loans[i].tanggal_kembali << "\n";
        idx.push_back(i);
    }
    if (idx.empty()) { cout << "Tidak ada peminjaman aktif.\n"; return; }
    cout << "Masukkan ID peminjaman yang dikembalikan: "; string lid; cin >> lid;

    int li = -1;
    for (int i=0;i<xpeminjaman;i++) if (loans[i].id_peminjaman==lid && loans[i].id_member==id_anggota && loans[i].status==1) { li = i; break; }
    if (li == -1) { cout << "LoanID tidak ditemukan atau tidak aktif.\n"; return; }
    cout << "Tanggal pengembalian (format dd/mm/yyyy - masukkan terpisah):\n";
    int dd, mm, yyyy; 
    cout << "Hari: "; cin >> dd;
    cout << "Bulan: "; cin >> mm;
    cout << "Tahun: "; cin >> yyyy;
    if (!tanggal_pasti(dd, mm, yyyy)) { cout << "Format tanggal salah atau tidak valid.\n"; return; }
    char buf[20]; sprintf(buf, "%02d/%02d/%04d", dd, mm, yyyy);
    string t = string(buf);
    time_t tr = tanggal_ke_waktu_custom(t);
    if (tr == (time_t)-1) { cout << "Format tanggal salah atau tidak valid.\n"; return; }
    time_t t_pinjam = tanggal_ke_waktu_custom(loans[li].tanggal_pinjam);
    if (t_pinjam == (time_t)-1) { cout << "Data tanggal peminjaman rusak. Tidak dapat memproses pengembalian.\n"; return; }
    if (difftime(tr, t_pinjam) < 0) {
        cout << "Pengembalian gagal: tanggal pengembalian lebih awal dari tanggal peminjaman. Periksa kembali.\n";
        return;
    }
    loans[li].status = 0; // tandai sudah kembali

    int telat = hari_diantara_custom(loans[li].tanggal_kembali, t); // hitung hari terlambat relatif ke due date
    loans[li].denda = telat > 0 ? telat * 1000 : 0; // tarif denda Rp1000 per hari (misal)
    
    for (int i=0;i<xbuku;i++) if (books[i].id_buku == loans[li].id_buku) { books[i].stok++; break; } // tambah stok kembali
    simpan_peminjaman(); simpan_buku(); // simpan perubahan
    cout << "Pengembalian dicatat. Denda: Rp " << loans[li].denda << "\n";
}

// ============================
// Registrasi akun (member/staff/admin)
// - input data
// - validasi tanggal lahir & email (pada member/staff untuk contoh)
// - status awal: Pending
// ============================
void registrasi_member() {
    if (xmember >= max_member) { cout << "Kapasitas member penuh!\n"; return; }
    member m;
    cin.ignore();
    cout << "Nama: "; getline(cin, m.nama);
    cout << "Username: "; getline(cin, m.username);
    if (member_username_keluar(m.username)) { cout << "Username sudah ada!\n"; return; }
    cout << "Password: "; getline(cin, m.password);

    while (true) {
        cout << "Tanggal Lahir (dd/mm/yyyy): ";
        getline(cin, m.tanggal_lahir);
        if (!m.tanggal_lahir.empty() && m.tanggal_lahir.back() == '\r') m.tanggal_lahir.pop_back();
        time_t tt = tanggal_ke_waktu_custom(m.tanggal_lahir);
        if (tt == (time_t)-1) {
            cout << "Format atau tanggal tidak valid. Pastikan dd/mm/yyyy dan tahun wajar (>=1900). Coba lagi.\n";
            continue;
        }
        int umur = hitung_umur_dari_tgl(m.tanggal_lahir);
        if (umur < 0) {
            cout << "Tanggal lahir berada di masa depan atau tidak valid. Coba lagi.\n";
            continue; 
        }
        cout << "Umur member: " << umur << " tahun.\n";
        break;
    }

    while (true) {
        cout << "Email (harus diakhiri dengan @gmail.com): ";
        getline(cin, m.email);
        if (!m.email.empty() && m.email.back() == '\r') m.email.pop_back();
        if (!email_valid_gmail(m.email)) {
            cout << "Email tidak valid. Pastikan berakhiran @gmail.com dan memiliki setidaknya 1 karakter sebelum '@'. Coba lagi.\n";
            continue;
        }
        break;
    }

    cout << "Alamat Rumah: "; getline(cin, m.alamat_rumah);
    m.id_member = ""; 
    m.status = "Pending"; // status awal Pending — perlu approval staff/admin
    members[xmember++] = m; // tambahkan ke array
    simpan_members(); // persist
    cout << "Registrasi member berhasil. Akun berada di status Pending. Tunggu persetujuan staff/admin.\n";
}

void registrasi_staff() {
    if (xstaff >= max_staff) { cout << "Kapasitas staff penuh!\n"; return; }
    staff s;
    cout << "ID Petugas (kosong - akan diisi setelah disetujui): (otomatis) \n";
    cin.ignore();
    cout << "Nama: "; getline(cin, s.nama);
    cout << "Username: "; getline(cin, s.username);
    
    if (staff_username_keluar (s.username)) { cout << "Username sudah ada!\n"; return; }
    cout << "Password: "; getline(cin, s.password);

    while (true) {
        cout << "Email (harus diakhiri dengan @gmail.com): ";
        getline(cin, s.email);
        if (!s.email.empty() && s.email.back() == '\r') s.email.pop_back();
        if (!email_valid_gmail(s.email)) {
            cout << "Email tidak valid. Pastikan berakhiran @gmail.com dan memiliki setidaknya 1 karakter sebelum '@'. Coba lagi.\n";
            continue;
        }
        break;
    }

    s.id_staff = ""; 
    s.status = "Pending";
    staffs[xstaff++] = s;
    simpan_staff();
    cout << "Registrasi staff selesai. Tunggu persetujuan admin.\n";
}

void registrasi_admin() {
    if (xadmin >= max_admin) { cout << "Jumlah admin sudah maksimal!\n"; return; }
    admin a;
    cin.ignore();
    cout << "Nama: "; getline(cin, a.nama);
    cout << "Username: "; getline(cin, a.username);
    if (admin_username_keluar (a.username)) { cout << "Username sudah ada!\n"; return; }
    cout << "Password: "; getline(cin, a.password);
    a.id_admin = ""; 
    a.status = "Pending";
    admins[xadmin++] = a;
    simpan_admin();
    cout << "Registrasi admin selesai. Tunggu persetujuan admin lain (atau jika belum ada admin, Anda tidak akan bisa login sampai ada admin yang menyetujui).\n";
}

// ============================
// Approval accounts (oleh admin) — mengubah status Pending -> Active atau remove
// ============================
void admin_approve_accounts() {
    cout << "\n=== Approval Accounts (Admin) ===\n";
    for (int i = 0; i < xadmin; i++) {
        if (admins[i].status == "Pending") {
            cout << "Admin index " << i << " | Name: " << admins[i].nama << " | username: " << admins[i].username << "\n";
            cout << "1=Approve, 2=Reject, 0=Skip : "; int c; cin >> c;
            if (c == 1) {
                admins[i].id_admin = pembuatan_id_otomatis("A-"); // berikan ID A-XXXX
                admins[i].status = "Active";
                cout << "Admin approved. ID: " << admins[i].id_admin << "\n";
            } else if (c == 2) {
                for (int k = i; k < xadmin-1; k++) admins[k] = admins[k+1]; // hapus admin
                xadmin--; i--;
                cout << "Admin rejected and removed.\n";
            }
            simpan_admin();
        }
    }

    for (int i = 0; i < xstaff; i++) {
        if (staffs[i].status == "Pending") {
            cout << "Staff index " << i << " | Name: " << staffs[i].nama << " | username: " << staffs[i].username << "\n";
            cout << "1=Approve, 2=Reject, 0=Skip : "; int c; cin >> c;
            if (c == 1) {
                staffs[i].id_staff = pembuatan_id_otomatis("S-"); // berikan ID S-XXXX
                staffs[i].status = "Active";
                cout << "Staff approved. ID: " << staffs[i].id_staff << "\n";
            } else if (c == 2) {
                for (int k = i; k < xstaff-1; k++) staffs[k] = staffs[k+1];
                xstaff--; i--;
                cout << "Staff rejected and removed.\n";
            }
            simpan_staff();
        }
    }

    for (int i = 0; i < xmember; i++) {
        if (members[i].status == "Pending") {
            cout << "Member index " << i << " | Name: " << members[i].nama << " | username: " << members[i].username << "\n";
            cout << "1=Approve, 2=Reject, 0=Skip : "; int c; cin >> c;
            if (c == 1) {
                members[i].id_member = pembuatan_id_otomatis("M-"); // berikan ID M-XXXX
                members[i].status = "Active";
                cout << "Member approved. ID: " << members[i].id_member << "\n";
            } else if (c == 2) {
                for (int k = i; k < xmember-1; k++) members[k] = members[k+1];
                xmember--; i--;
                cout << "Member rejected and removed.\n";
            }
            simpan_members();
        }
    }
}

// Staff juga bisa menyetujui members (fungsi terpisah)
void staff_menyetujui_members() {
    cout << "\n=== Approval Members (Staff) ===\n";
    for (int i = 0; i < xmember; i++) {
        if (members[i].status == "Pending") {
            cout << "Member index " << i << " | Name: " << members[i].nama << " | username: " << members[i].username << "\n";
            cout << "1=Approve, 2=Reject, 0=Skip : "; int c; cin >> c;
            if (c == 1) {
                members[i].id_member = pembuatan_id_otomatis("M-");
                members[i].status = "Active";
                cout << "Member approved. ID: " << members[i].id_member << "\n";
            } else if (c == 2) {
                for (int k = i; k < xmember-1; k++) members[k] = members[k+1];
                xmember--; i--;
                cout << "Member rejected and removed.\n";
            }
            simpan_members();
        }
    }
}

// ============================
// Fungsi login (admin, staff, member)
// Mengembalikan index pada array jika berhasil login, -1 jika gagal.
// Memeriksa juga apakah akun sudah aktif (status == "Active")
// ============================
int login_staff() {
    string user, pass;
    cout << "Username: "; cin >> user;
    cout << "Password: "; cin >> pass;
    for (int i = 0; i < xstaff; i++) {
        if (staffs[i].username == user && staffs[i].password == pass) {
            if (staffs[i].status != "Active") {
                cout << "Akun staff belum aktif. Tunggu approval admin.\n";
                return -1;
            }
            return i; // index staff yang login
        }
    }
    return -1; // gagal login
}

int login_member() {
    string user, pass;
    cout << "Username: "; cin >> user;
    cout << "Password: "; cin >> pass;
    for (int i = 0; i < xmember; i++) {
        if (members[i].username == user && members[i].password == pass) {
            if (members[i].status != "Active") {
                cout << "Akun member belum aktif. Tunggu approval staff/admin.\n";
                return -1;
            }
            return i;
        }
    }
    return -1;
}

int login_admin() {
    string user, pass;
    cout << "Username Admin: "; cin >> user;
    cout << "Password Admin: "; cin >> pass;
    for (int i = 0; i < xadmin; i++) {
        if (admins[i].username == user && admins[i].password == pass) {
            if (admins[i].status != "Active") {
                cout << "Akun admin belum aktif. Tunggu approval admin existing.\n";
                return -1;
            }
            return i;
        }
    }
    return -1;
}

// ============================
// Menu untuk admin, staff, member (loop interaktif)
// Menyajikan opsi-opsi sesuai peran.
// ============================
void menu_admin(int admin_index) {
    int pilih;
    do {
        cout << "\n=== MENU ADMIN (" << admins[admin_index].nama << ") ===\n";
        cout << "1. Tambah Staff (registrasi staff)\n";
        cout << "2. Lihat Staff\n";
        cout << "3. Hapus Staff\n";
        cout << "4. Hapus Member\n";
        cout << "5. Hapus Akun Admin (hanya akun Anda sendiri)\n";
        cout << "6. Approve Accounts (admins/staff/members)\n";
        cout << "7. Lihat Semua Riwayat Peminjaman\n";
        cout << "8. Lihat Semua Member\n";
        cout << "9. Tambah Buku\n";
        cout << "10. Lihat Buku (urut judul)\n";
        cout << "11. Hapus Buku\n";
        cout << "0. Keluar Admin\n";
        cout << "Pilih: "; cin >> pilih;
        switch (pilih) {
            case 1: registrasi_staff(); break;
            case 2: {
                cout << left << setw(10) << "ID" << setw(25) << "Nama" << setw(20) << "Username" << setw(12) << "Status" << endl;
                for (int i=0;i<xstaff;i++) cout << left << setw(10) << staffs[i].id_staff << setw(25) << staffs[i].nama << setw(20) << staffs[i].username << setw(12) << staffs[i].status << endl;
                break;
            }
            case 3: hapus_staff_by_id_interactive(); break;
            case 4: hapus_member_by_id_interactive(); break;
            case 5: {
                cout << "Yakin ingin menghapus akun admin Anda sendiri? (y/n): "; char ok; cin >> ok;
                if (ok == 'y' || ok == 'Y') {
                    for (int i = admin_index; i < xadmin - 1; i++) admins[i] = admins[i+1];
                    xadmin--;
                    simpan_admin();
                    cout << "Akun admin Anda telah dihapus. Keluar dari menu admin.\n";
                    return;
                } else cout << "Batal menghapus akun.\n";
                break;
            }
            case 6: admin_approve_accounts(); break;
            case 7: {
                cout << left << setw(12) << "LoanID" << setw(12) << "Member" << setw(10) << "Book" << setw(12) << "TglPinjam" << setw(12) << "Due" << setw(12) << "Return" << setw(12) << "Status" << setw(8) << "Denda" << endl;
                for (int i=0;i<xpeminjaman;i++){
                    string st;
                    if (loans[i].status==1) st="Dipinjam";
                    else if (loans[i].status==0) st="Kembali";
                    else if (loans[i].status==2) st="Pending";
                    else st="Ditolak";
                    cout << left << setw(12) << loans[i].id_peminjaman << setw(12) << loans[i].id_member << setw(10) << loans[i].id_buku << setw(12) << loans[i].tanggal_pinjam << setw(12) << loans[i].tanggal_kembali << setw(12) << "-" << setw(12) << st << setw(8) << loans[i].denda << endl;
                }
                break;
            }
            case 8: {
                cout << left << setw(12) << "ID" << setw(25) << "Nama" << setw(20) << "Username" << setw(12) << "Status" << endl;
                for (int i=0;i<xmember;i++) cout << left << setw(12) << members[i].id_member << setw(25) << members[i].nama << setw(20) << members[i].username << setw(12) << members[i].status << endl;
                break;
            }
            case 9: tambah_buku(); break;
            case 10: tampil_buku_urut(); break;
            case 11: hapus_buku (); break;
            case 0: cout << "Keluar Admin...\n"; break;
            default: cout << "Pilihan tidak valid.\n";
        }
    } while (pilih != 0);
}

void staff_menu(int staff_index) {
    int pilih;
    do {
        cout << "\n=== MENU STAF (" << staffs[staff_index].nama << ") ===\n";
        cout << "1. Tambah Buku\n";
        cout << "2. Tampilkan Semua Buku (urut judul alfabet)\n";
        cout << "3. Proses Registrasi Member (approve)\n";
        cout << "4. Proses Permintaan Peminjaman\n";
        cout << "5. Hapus Buku\n";
        cout << "6. Hapus Member (hapus akun member)\n";
        cout << "0. Logout\n";
        cout << "Pilih: "; cin >> pilih;
        switch (pilih) {
            case 1: tambah_buku(); break;
            case 2: tampil_buku_urut(); break;
            case 3: staff_menyetujui_members(); break;
            case 4: staff_proses_permohonan_peminjaman(); break;
            case 5: hapus_buku (); break;
            case 6: hapus_member_by_id_interactive(); break;
            case 0: cout << "Logout...\n"; break;
            default: cout << "Pilihan tidak valid.\n";
        }
    } while (pilih != 0);
}

void member_menu(int member_index) {
    string id_anggota = members[member_index].id_member;
    int pilih;
    do {
        cout << "\n=== MENU MEMBER ===\n";
        cout << "1. Lihat Buku (urut judul alfabet)\n";
        cout << "2. Ajukan Peminjaman (mencari judul substring)\n";
        cout << "3. Kembalikan Buku\n";
        cout << "4. Lihat Peminjaman Saya\n";
        cout << "0. Logout\n";
        cout << "Pilih: "; cin >> pilih;
        switch (pilih) {
            case 1: tampil_buku_urut(); break;
            case 2: ajukan_peminjaman_member(id_anggota); break;
            case 3: member_kembalikan_buku(id_anggota); break;
            case 4: tampil_data_peminjaman(id_anggota); break;
            case 0: cout << "Logout...\n"; break;
            default: cout << "Pilihan tidak valid.\n";
        }
    } while (pilih != 0);
}

// ============================
// Menu utama program (inisialisasi & loop utama)
// - memanggil fungsi pembacaan file di awal
// - menyimpan semua data ke file sebelum keluar
// ============================
void main_menu() {
    srand((unsigned)time(NULL)); // seed random untuk pembuatan ID acak
    menampilkan_buku();          // load buku dari file (mengisi books dan xbuku)
    menampilkan_peminjaman();    // load peminjaman
    menampilkan_staffs();        // load staffs
    menampilkan_members();       // load members
    menampilkan_admin();         // load admins

    int role;
    do {
        cout << "\n=== SISTEM PERPUSTAKAAN (MENU UTAMA) ===\n";
        cout << "1. Login Admin\n";
        cout << "2. Login Staff\n";
        cout << "3. Login Member\n";
        cout << "4. Registrasi Admin\n";
        cout << "5. Registrasi staff \n";
        cout << "6. Registrasi member\n";
        cout << "0. Keluar\n";
        cout << "Pilih: "; cin >> role;
        switch (role) {
            case 1: {
                int idx = login_admin();
                if (idx != -1) {
                    cout << "\nSelamat datang Admin, " << admins[idx].nama << "!\n";
                    menu_admin(idx);
                } else cout << "Login admin gagal atau akun belum aktif!\n";
                break;
            }
            case 2: {
                int idx = login_staff();
                if (idx != -1) {
                    cout << "\nSelamat datang, " << staffs[idx].nama << "!\n";
                    staff_menu(idx);
                } else cout << "Login gagal atau akun belum aktif!\n";
                break;
            }
            case 3: {
                int idx = login_member();
                if (idx != -1) {
                    cout << "\nSelamat datang, " << members[idx].nama << "!\n";
                    member_menu(idx);
                } else cout << "Login gagal atau akun belum aktif!\n";
                break;
            }
            case 4: {
                registrasi_admin();
                break;
            }
            case 5: {
                registrasi_staff();
                break;
            }
            case 6: {
                registrasi_member();
                break;
            }
            case 0: cout << "Keluar dari program.\n"; break;
            default: cout << "Pilihan tidak valid.\n";
        }
    } while (role != 0);
    
    // sebelum keluar, simpan semua data ke file
    simpan_buku(); simpan_members(); simpan_staff(); simpan_admin(); simpan_peminjaman();
}

int main() {
    cout << "=== SISTEM PERPUSTAKAAN ===\n";
    cout << "Semua akun harus registrasi. Setelah registrasi, akun berstatus Pending dan harus disetujui lewat menu.\n";
    cout << "ID otomatis (A-XXXX / S-XXXX / M-XXXX) akan diberikan saat approval.\n";
    main_menu(); // panggil menu utama
    cout << "Terima kasih, program selesai.\n";
    return 0;
}
