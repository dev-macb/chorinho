import unittest

from scripts.metricas_ui import resumir


class TesteMetricas(unittest.TestCase):
    def test_media_ponderada_com_tela_ociosa(self):
        telas, perdas, invalidas = resumir([
            "UI,1,menu,1000000,1,1", "UI_T,1,4000,2000,3500,200,40",
            "Outro log do firmware", "UI_H,1,1000,2000,1800,0",
            "UI,2,menu,3000000,0,0", "UI_T,2,0,0,0,0,0", "UI_H,2,1200,1800,1600,0",
        ])
        self.assertEqual((perdas, invalidas), (0, 0))
        self.assertEqual(telas["menu"].linha("menu"),
                         ["menu", 4000000, 1, 1, 4000, 2000, 3500, 0.5, 0.1, 1200, 1600])

    def test_descarta_janelas_truncadas_e_ids_diferentes(self):
        telas, perdas, invalidas = resumir([
            "UI,5,menu,5000,1,0", "UI_T,6,300,300,300,0,0", "UI_H,5,1,2,2,0",
            "UI,7,sd,100,0,0", "UI_T,7,0,0,0,0,0", "UI_H,7,10,90,90,3",
            "UI,8,menu,100,0,0", "UI_T,8,120,120,120,0,0", "UI,9,menu,100,1,0",
        ])
        self.assertEqual(list(telas), ["sd"])
        self.assertEqual((perdas, invalidas), (3, 3))
