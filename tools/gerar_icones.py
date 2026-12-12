#!/usr/bin/env python3
"""Gera os icones ilustrados do menu V4.5 do Tomodachi Life Save Editor.

Desenho 100% nosso (PIL), o mais parecido possivel com as coisas do
jogo para reconhecimento imediato: silhueta e cores marcantes de cada
categoria. NENHUM asset extraido do jogo/Nintendo.

Saida: gfx/icon_<categoria>.png, 96x96 RGBA transparente, embutidos no
app pelo atlas tex3ds (gfx/sprites.t3s).
"""
import os
from PIL import Image, ImageDraw

S = 96
OUT = os.path.join(os.path.dirname(__file__), "..", "gfx")
INK = (43, 24, 64, 255)  # contorno roxo escuro da familia


def canvas():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def save(img, name):
    img.save(os.path.join(OUT, name))
    print(name)


def dinheiro():
    img, d = canvas()
    # saco de dinheiro dourado com moeda
    d.ellipse([18, 34, 78, 90], fill=(255, 196, 0, 255), outline=INK, width=4)
    d.polygon([(38, 34), (58, 34), (64, 16), (52, 22), (48, 12), (44, 22), (32, 16)], fill=(255, 170, 0, 255), outline=INK)
    d.rectangle([36, 30, 60, 38], fill=(160, 90, 20, 255), outline=INK, width=3)
    d.ellipse([36, 48, 60, 72], fill=(255, 224, 90, 255), outline=INK, width=3)
    d.text((44, 52), "$", fill=(160, 90, 20, 255))
    d.ellipse([62, 66, 84, 88], fill=(255, 214, 40, 255), outline=INK, width=3)
    d.text((69, 71), "$", fill=(160, 90, 20, 255))
    save(img, "icon_dinheiro.png")


def roupas():
    img, d = canvas()
    # camiseta rosa com listras (roupa classica do jogo)
    d.polygon([(32, 16), (16, 26), (10, 46), (26, 50), (26, 84), (70, 84),
               (70, 50), (86, 46), (80, 26), (64, 16), (56, 26), (40, 26)],
              fill=(255, 105, 180, 255), outline=INK, width=4)
    for y in (56, 66, 76):
        d.line([28, y, 68, y], fill=(255, 255, 255, 255), width=5)
    d.arc([38, 12, 58, 32], 0, 180, fill=INK, width=4)
    save(img, "icon_roupas.png")


def chapeus():
    img, d = canvas()
    # bone azul com aba
    d.pieslice([18, 14, 78, 74], 180, 360, fill=(40, 140, 255, 255), outline=INK, width=4)
    d.rectangle([18, 42, 78, 50], fill=(30, 110, 220, 255), outline=INK, width=3)
    d.ellipse([8, 48, 88, 62], fill=(255, 90, 90, 255), outline=INK, width=4)
    d.ellipse([42, 12, 54, 22], fill=(255, 220, 0, 255), outline=INK, width=3)
    d.line([48, 20, 48, 44], fill=INK, width=3)
    save(img, "icon_chapeus.png")


def comidas():
    img, d = canvas()
    # hamburguer
    d.pieslice([14, 22, 82, 62], 180, 360, fill=(245, 176, 90, 255), outline=INK, width=4)
    for x, y in [(34, 32), (48, 27), (62, 32)]:
        d.ellipse([x, y, x + 6, y + 4], fill=(255, 245, 200, 255))
    d.polygon([(14, 52), (30, 60), (42, 52), (54, 60), (66, 52), (82, 58), (82, 50), (14, 50)],
              fill=(90, 200, 90, 255), outline=INK, width=3)
    d.rectangle([16, 58, 80, 68], fill=(120, 70, 35, 255), outline=INK, width=3)
    d.polygon([(20, 68), (76, 68), (48, 80)], fill=(255, 200, 40, 255), outline=INK)
    d.pieslice([14, 62, 82, 92], 0, 180, fill=(245, 176, 90, 255), outline=INK, width=4)
    save(img, "icon_comidas.png")


def especiais():
    img, d = canvas()
    # bolo de festa com cereja (comida especial)
    d.rectangle([18, 52, 78, 84], fill=(255, 150, 200, 255), outline=INK, width=4)
    d.rectangle([26, 34, 70, 54], fill=(255, 220, 240, 255), outline=INK, width=4)
    for x in range(22, 76, 10):
        d.ellipse([x, 48, x + 8, 58], fill=(255, 255, 255, 255), outline=INK, width=2)
    d.line([48, 32, 54, 18], fill=(90, 160, 60, 255), width=4)
    d.ellipse([40, 14, 56, 30], fill=(230, 30, 50, 255), outline=INK, width=3)
    d.ellipse([44, 17, 49, 22], fill=(255, 200, 200, 255))
    for x, c in [(30, (255, 220, 0, 255)), (48, (80, 200, 255, 255)), (64, (120, 230, 120, 255))]:
        d.ellipse([x, 66, x + 7, 73], fill=c, outline=INK, width=2)
    save(img, "icon_especiais.png")


def interiores():
    img, d = canvas()
    # sofa com luminaria (interior de apartamento)
    d.rectangle([12, 44, 84, 72], fill=(120, 90, 220, 255), outline=INK, width=4)
    d.rectangle([8, 56, 26, 82], fill=(95, 65, 190, 255), outline=INK, width=4)
    d.rectangle([70, 56, 88, 82], fill=(95, 65, 190, 255), outline=INK, width=4)
    d.rectangle([26, 62, 70, 82], fill=(150, 120, 240, 255), outline=INK, width=3)
    d.line([48, 46, 48, 80], fill=INK, width=3)
    d.polygon([(68, 12), (88, 12), (84, 28), (72, 28)], fill=(255, 220, 90, 255), outline=INK)
    d.line([78, 30, 78, 44], fill=INK, width=4)
    d.rectangle([16, 12, 46, 40], fill=(170, 225, 255, 255), outline=INK, width=3)
    d.line([31, 12, 31, 40], fill=INK, width=3)
    d.line([16, 26, 46, 26], fill=INK, width=3)
    d.ellipse([36, 15, 43, 22], fill=(255, 220, 0, 255))
    save(img, "icon_interiores.png")


def tesouros():
    img, d = canvas()
    # bau de tesouro com moedas e gema
    d.pieslice([14, 26, 82, 66], 180, 360, fill=(150, 95, 45, 255), outline=INK, width=4)
    d.rectangle([14, 46, 82, 82], fill=(120, 72, 32, 255), outline=INK, width=4)
    d.rectangle([14, 44, 82, 52], fill=(255, 196, 0, 255), outline=INK, width=3)
    d.rectangle([42, 44, 54, 64], fill=(255, 214, 40, 255), outline=INK, width=3)
    d.ellipse([45, 50, 51, 56], fill=INK)
    for x in (24, 62):
        d.ellipse([x, 30, x + 12, 42], fill=(255, 220, 60, 255), outline=INK, width=3)
    d.polygon([(48, 12), (58, 24), (48, 36), (38, 24)], fill=(90, 220, 255, 255), outline=INK)
    save(img, "icon_tesouros.png")


def itens():
    img, d = canvas()
    # caixa de presente (goods/itens)
    d.rectangle([20, 40, 76, 86], fill=(70, 190, 170, 255), outline=INK, width=4)
    d.rectangle([14, 28, 82, 44], fill=(50, 160, 145, 255), outline=INK, width=4)
    d.rectangle([43, 28, 53, 86], fill=(255, 220, 0, 255), outline=INK, width=3)
    d.ellipse([26, 8, 48, 28], outline=(255, 105, 180, 255), width=7)
    d.ellipse([48, 8, 70, 28], outline=(255, 105, 180, 255), width=7)
    save(img, "icon_itens.png")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    dinheiro(); roupas(); chapeus(); comidas()
    especiais(); interiores(); tesouros(); itens()
