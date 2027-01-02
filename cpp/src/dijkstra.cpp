#include "../include/dijkstra.h"
#include <limits>

// 1. Dijkstra dung mang thuong - Do phuc tap O(V^2)
DijkstraResult dijkstraArray(int n, const std::vector<std::vector<AdjEdge>>& adj, int src) {
    double voCuc = std::numeric_limits<double>::infinity();

    DijkstraResult ketQua;
    ketQua.dist.assign(n, voCuc);      // Khoang cach ngan nhat tu dinh bat dau
    ketQua.parent.assign(n, -1);     // Dinh cha de truy vet duong di
    ketQua.relaxations = 0;          // So lan cap nhat canh

    std::vector<bool> daTham(n, false); // Danh dau dinh da chot

    if (src < 0 || src >= n) {
        return ketQua;
    }

    ketQua.dist[src] = 0.0;

    for (int buoc = 0; buoc < n; ++buoc) {
        int dinhNhoNhat = -1;
        double khoangCachNho = voCuc;

        // Quet mang de tim dinh chua chot co khoang cach nho nhat
        for (int i = 0; i < n; ++i) {
            if (!daTham[i] && ketQua.dist[i] < khoangCachNho) {
                khoangCachNho = ketQua.dist[i];
                dinhNhoNhat = i;
            }
        }

        if (dinhNhoNhat == -1) {
            break;
        }

        daTham[dinhNhoNhat] = true; // Chot dinh nay

        // Xet cac canh ke de cap nhat khoang cach
        for (int i = 0; i < (int)adj[dinhNhoNhat].size(); ++i) {
            int dinhKe = adj[dinhNhoNhat][i].to;
            double trongSo = adj[dinhNhoNhat][i].weight;

            if (dinhKe < 0 || dinhKe >= n || daTham[dinhKe]) {
                continue;
            }

            if (ketQua.dist[dinhNhoNhat] + trongSo < ketQua.dist[dinhKe]) {
                ketQua.dist[dinhKe] = ketQua.dist[dinhNhoNhat] + trongSo;
                ketQua.parent[dinhKe] = dinhNhoNhat;
                ketQua.relaxations++;
            }
        }
    }

    return ketQua;
}

// 2. Dijkstra dung Indexed Min-Heap (mang thuong) - Do phuc tap O((V + E) log V)
DijkstraResult dijkstraIndexedHeap(int n, const std::vector<std::vector<AdjEdge>>& adj, int src) {
    double voCuc = std::numeric_limits<double>::infinity();

    DijkstraResult ketQua;
    ketQua.dist.assign(n, voCuc);
    ketQua.parent.assign(n, -1);
    ketQua.relaxations = 0;

    std::vector<int> cayHeap(n, -1);     // Luu ma dinh tai vi tri i trong heap
    std::vector<int> viTriTrongHeap(n, -1); // Luu vi tri cua dinh trong heap (-1 neu chua co)
    std::vector<bool> daChot(n, false);  // Danh dau dinh da chot
    int soLuongHeap = 0;

    if (src < 0 || src >= n) {
        return ketQua;
    }

    // Dua dinh bat dau vao heap
    ketQua.dist[src] = 0.0;
    cayHeap[0] = src;
    viTriTrongHeap[src] = 0;
    soLuongHeap = 1;

    while (soLuongHeap > 0) {
        // Lay dinh co khoang cach nho nhat o goc heap
        int dinhHienTai = cayHeap[0];
        soLuongHeap--;

        if (soLuongHeap > 0) {
            int dinhCuoi = cayHeap[soLuongHeap];
            cayHeap[0] = dinhCuoi;
            viTriTrongHeap[dinhCuoi] = 0;

            // Ha xuong de giu thu tu heap nho nhat o tren
            int chiSo = 0;
            while (true) {
                int conTrai = 2 * chiSo + 1;
                int conPhai = 2 * chiSo + 2;
                int nhoNhat = chiSo;

                if (conTrai < soLuongHeap && ketQua.dist[cayHeap[conTrai]] < ketQua.dist[cayHeap[nhoNhat]]) {
                    nhoNhat = conTrai;
                }
                if (conPhai < soLuongHeap && ketQua.dist[cayHeap[conPhai]] < ketQua.dist[cayHeap[nhoNhat]]) {
                    nhoNhat = conPhai;
                }
                if (nhoNhat == chiSo) {
                    break;
                }

                // Doi cho 2 dinh va cap nhat lai vi tri
                int tamA = cayHeap[chiSo];
                int tamB = cayHeap[nhoNhat];
                cayHeap[chiSo] = tamB;
                cayHeap[nhoNhat] = tamA;
                viTriTrongHeap[tamB] = chiSo;
                viTriTrongHeap[tamA] = nhoNhat;

                chiSo = nhoNhat;
            }
        }
        viTriTrongHeap[dinhHienTai] = -1;

        if (daChot[dinhHienTai]) {
            continue;
        }
        daChot[dinhHienTai] = true; // Chot dinh nay

        // Duyet cac canh ke
        for (int i = 0; i < (int)adj[dinhHienTai].size(); ++i) {
            int dinhKe = adj[dinhHienTai][i].to;
            double trongSo = adj[dinhHienTai][i].weight;

            if (dinhKe < 0 || dinhKe >= n || daChot[dinhKe]) {
                continue;
            }

            if (ketQua.dist[dinhHienTai] + trongSo < ketQua.dist[dinhKe]) {
                ketQua.dist[dinhKe] = ketQua.dist[dinhHienTai] + trongSo;
                ketQua.parent[dinhKe] = dinhHienTai;
                ketQua.relaxations++;

                // Them moi neu chua co trong heap, sau do day len neu nho hon cha
                int chiSo = viTriTrongHeap[dinhKe];
                if (chiSo == -1) {
                    chiSo = soLuongHeap;
                    cayHeap[chiSo] = dinhKe;
                    viTriTrongHeap[dinhKe] = chiSo;
                    soLuongHeap++;
                }

                while (chiSo > 0) {
                    int chiSoCha = (chiSo - 1) / 2;
                    if (ketQua.dist[cayHeap[chiSo]] >= ketQua.dist[cayHeap[chiSoCha]]) {
                        break;
                    }

                    int tamA = cayHeap[chiSo];
                    int tamB = cayHeap[chiSoCha];
                    cayHeap[chiSo] = tamB;
                    cayHeap[chiSoCha] = tamA;
                    viTriTrongHeap[tamB] = chiSo;
                    viTriTrongHeap[tamA] = chiSoCha;

                    chiSo = chiSoCha;
                }
            }
        }
    }

    return ketQua;
}
